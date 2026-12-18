const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const { test } = require('node:test');

const source = fs.readFileSync(path.join(__dirname, '../src/WebUi.h'), 'utf8').replaceAll('\r\n', '\n');
const preview = fs.readFileSync(path.join(__dirname, '../previews/BLDC_Fold.html'), 'utf8').replaceAll('\r\n', '\n');
const markup = source.slice(source.indexOf('<!DOCTYPE'), source.lastIndexOf(')HTML"')).trim();
const live = markup.replace('const single=__SINGLE__,legacyShared=__SHARED__,mixedGan=__MIXED_GAN__;',
    'const single=true,legacyShared=false,mixedGan=false;');
const script = live.match(/<script>([\s\S]+)<\/script>/)[1];
const fixture = preview.slice(preview.indexOf('const simDefaults='), preview.indexOf('ws={readyState:1'));
const initialState = vm.runInNewContext(fixture + '\ndemoState');

test('offline preview matches firmware apart from the simulated transport', () => {
    const cleaned = preview.trim()
        .replace(/<meta http-equiv="Content-Security-Policy"[^>]+><!--[^]*?-->/, '')
        .replace(/const simDefaults=[\s\S]*?(?=\n\}\)\(\);)/, 'connect()');
    assert.equal(cleaned, live);
});

function browser(single = true) {
    class Element {
        constructor() {
            this.value = '0';
            this.style = { removeProperty() {} };
            this.dataset = {};
            this.classList = { toggle() {} };
            this.validity = { valid: true };
        }
        get valueAsNumber() { return Number(this.value); }
        setAttribute(name, value) { this[name] = value; }
        addEventListener() {}
        replaceChildren() {}
        append() {}
        closest() { return this; }
        querySelector() { return this; }
        getBoundingClientRect() { return { left: 100, width: 190 }; }
        focus() {}
        blur() {}
        setPointerCapture(id) { this.captured = id; }
        hasPointerCapture(id) { return this.captured === id; }
        releasePointerCapture() { this.captured = undefined; }
    }
    const ids = new Map([...live.matchAll(/\bid="([^"]+)"/g)].map(([, id]) => [id, new Element()]));
    const item = id => ids.get(id);
    const documentEvents = new Map(), windowEvents = new Map();
    const listen = (events, name, handler) => events.set(name, [...(events.get(name) || []), handler]);
    const messages = [], sockets = [], intervals = new Map(), timeouts = new Map();
    let time = 0, timerId = 0;
    class WebSocket {
        static OPEN = 1;
        constructor() { this.readyState = 1; sockets.push(this); }
        send(packet) { messages.push(JSON.parse(packet)); }
        close() { this.readyState = 3; }
    }
    const selectors = new Map();
    const select = selector => {
        if (!selectors.has(selector)) selectors.set(selector, new Element());
        return selectors.get(selector);
    };
    const marks = [-1, 0, 1].map(mark => {
        const button = new Element();
        button.dataset.recoveryMark = String(mark);
        return button;
    });
    const leds = ['green','red','strobe'].map(mode => {
        const button = new Element();
        button.dataset.ledMode = mode;
        return button;
    });
    const document = {
        getElementById: item,
        querySelector: select,
        querySelectorAll: selector => selector === '[data-recovery-mark]' ? marks :
            selector === '[data-led-mode]' ? leds : [],
        createElement: () => new Element(),
        addEventListener: (event, handler) => listen(documentEvents, event, handler),
        hidden: false,
    };
    const context = {
        document,
        window: { addEventListener: (event, handler) => listen(windowEvents, event, handler) },
        location: { hostname: 'offline' }, HTMLElement: Element, WebSocket, URLSearchParams,
        performance: { now: () => time },
        setTimeout: (callback, period) => { timeouts.set(++timerId, { callback, period }); return timerId; },
        setInterval: (callback, period) => { intervals.set(++timerId, { callback, period }); return timerId; },
        clearInterval: id => intervals.delete(id),
        console: { error: error => { throw error instanceof Error ? error : Error(String(error)); } },
    };
    vm.runInNewContext(single ? script : script.replace("const single=true", "const single=false"), context);
    const receive = state => sockets.at(-1).onmessage({ data: JSON.stringify(state) });
    const data = structuredClone(initialState);
    const c = data.carriages[0];
    Object.assign(c, {
        ready: true, powered: true, centered: true, calibrated: true, canZero: true,
        centreRawTicks: '-9223372036854775808', trackMinM: -9.3584195, trackMaxM: 9.3584195,
        position: -4, target: 0, actualKmh: 0, requestedKmh: 5, targetKmh: 0, dshotOutput: 0,
    });
    receive(data);
    return {
        item, data, receive, messages, sockets, marks, leds,
        windowEvent: event => windowEvents.get(event).forEach(handler => handler()),
        documentEvent: (event, hidden) => { document.hidden = hidden; documentEvents.get(event).forEach(handler => handler()); },
        advance: ms => { time += ms; },
        tick: period => { for (const entry of intervals.values()) if (entry.period === period) entry.callback(); },
        timeout: period => [...timeouts.values()].find(entry => entry.period === period).callback(),
    };
}

const pointer = (clientX, pointerId = 1) => ({ button: 0, pointerId, clientX, preventDefault() {} });

test('rail picks the same centre metres for preview, payload and acknowledged point', () => {
    const tab = browser();
    const target = tab.item('target');
    target.onpointerdown(pointer(155));
    assert.equal(tab.item('targetMetres').textContent, '-4.000 м');
    assert.ok(Math.abs(parseFloat(tab.item('node1').style.left) - 100 * 5.5 / 19) < 1e-10);
    target.onpointermove(pointer(235));
    assert.equal(tab.item('targetMetres').textContent, '4.000 м');
    target.onpointerup(pointer(155));
    const message = tab.messages.at(-1);
    assert.deepEqual({ ...message, position: Number(message.position.toFixed(5)) },
        { type: 'target', carriage: 1, position: -4 });
    tab.data.carriages[0].target = message.position;
    tab.receive(tab.data);
    assert.equal(tab.item('targetMetres').textContent, '-4.000 м');
    assert.equal(tab.item('centreRawTicks').textContent, '-9223372036854775808');
    assert.equal(tab.item('pos').textContent, '-4.000 м');
    assert.equal(tab.item('liveRequested').textContent, '5.0 км/год');
    assert.equal(tab.item('liveDshot').textContent, '0 DShot');
});

test('cancelled or stale rail gestures never send movement', () => {
    const tab = browser();
    const target = tab.item('target');
    const before = tab.messages.length;
    target.onpointerdown(pointer(155));
    target.onpointercancel(pointer(155));
    target.onpointerup(pointer(155));
    target.onpointerdown(pointer(235));
    target.onlostpointercapture(pointer(235));
    target.onpointerup(pointer(235));
    target.onpointerdown(pointer(235));
    tab.windowEvent('blur');
    target.onpointerup(pointer(235));
    target.onpointerdown(pointer(235));
    tab.data.trackLengths[0] = 17;
    tab.receive(tab.data);
    target.onpointerup(pointer(235));
    assert.equal(tab.messages.length, before);
});

test('jog sends keepalives and stops on lost capture, hidden page and stale telemetry', () => {
    const tab = browser();
    const right = tab.item('right');
    right.onpointerdown(pointer(100));
    assert.deepEqual(tab.messages.at(-1), { type: 'jog', carriage: 1, direction: 'right' });
    tab.tick(100);
    assert.equal(tab.messages.filter(message => message.direction === 'right').length, 2);
    right.onpointerup(pointer(100));
    assert.equal(tab.messages.at(-1).direction, 'stop');
    right.onpointerdown(pointer(100));
    right.onlostpointercapture(pointer(100));
    assert.equal(tab.messages.at(-1).direction, 'stop');
    right.onpointerdown(pointer(100));
    tab.documentEvent('visibilitychange', true);
    assert.equal(tab.messages.at(-1).direction, 'stop');
    tab.documentEvent('visibilitychange', false);
    right.onpointerdown(pointer(100));
    tab.advance(500);
    tab.tick(100);
    assert.equal(tab.messages.at(-1).direction, 'stop');
    const count = tab.messages.length;
    tab.tick(100);
    assert.equal(tab.messages.length, count);
    tab.sockets[0].onclose({ code: 1006 });
    tab.timeout(1000);
    tab.receive(tab.data);
    assert.equal(tab.sockets.length, 2);
    assert.equal(tab.messages.at(-1).type, 'heartbeat');
});


test('a change of active carriage stops the original jog and cancels its pending rail point', () => {
    const tab = browser(false);
    const target = tab.item('target');
    target.onpointerdown(pointer(235, 2));
    tab.item('right').onpointerdown(pointer(100));
    tab.data.soloReady = false;
    tab.data.carriages.push({ ...tab.data.carriages[0], position: 2, target: 3 });
    tab.data.ui.selected = 2;
    tab.receive(tab.data);
    assert.deepEqual(tab.messages.at(-1), { type: 'jog', carriage: 1, direction: 'stop' });
    target.onpointerup(pointer(235, 2));
    assert.equal(tab.messages.some(message => message.type === 'target'), false);
    assert.equal(tab.item('pos').textContent, '2.000 м');
});

test('reports have valid scripts and name the central speed and ESC command separately', () => {
    for (const name of ['LogPage.h', 'LastRunPage.h']) {
        const content = fs.readFileSync(path.join(__dirname, '../src', name), 'utf8');
        const code = content.match(/<script>([\s\S]+?)<\/script>/)[1];
        assert.doesNotThrow(() => new vm.Script(code));
        assert.doesNotMatch(code, /wheelSpeed[12]|rpmAtPeak|peakRpm/);
    }
});

test('overrun shows measured coordinates and excess without clipping the marker', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    tab.data.trackLengths[0] = 10;
    Object.assign(c, {
        position: -5.127, trackMinM: -5, trackMaxM: 5, trackOverrun: true,
        ready: false, fault: 'TrackOverrun', localFaultReset: true,
    });
    tab.receive(tab.data);
    assert.equal(tab.item('pos').textContent, '-5.127 м');
    assert.match(tab.item('trackOverrun').textContent, /-5\.127 м.*-5 м.*0\.127 м/);
    assert.ok(parseFloat(tab.item('node1').style.left) < 0);
    assert.ok(!tab.item('markRecovery').hidden);
    c.position=-5.0001;
    tab.receive(tab.data);
    assert.equal(tab.item('pos').textContent, '-5.0001 м');
    assert.match(tab.item('trackOverrun').textContent, /0\.0001 м/);
    tab.item('recoveryReset').onclick();
    assert.equal(tab.messages.at(-1).type, 'fault_reset');
    for (const [index, mark] of [-1, 0, 1].entries()) {
        const count = tab.messages.length;
        tab.marks[index].onclick();
        assert.equal(tab.messages.length, count+1);
        assert.equal(tab.item('markConfirmPanel').hidden, true);
        assert.deepEqual({ ...tab.messages.at(-1) }, { type: 'zero', carriage: 1, mark, verified: true });
    }
    c.canZero = false;
    tab.receive(tab.data);
    assert.ok(tab.marks.every(button => button.disabled));
});

test('lost calibration removes the position and keeps the mark panel visible', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    Object.assign(c, { centered: false, position: undefined, centreRawTicks: '0' });
    tab.receive(tab.data);
    assert.equal(tab.item('pos').textContent, '—');
    assert.equal(tab.item('node1').hidden, true);
    assert.ok(!tab.item('markRecovery').hidden);
    assert.equal(tab.item('centreRawTicks').textContent, '0');
});

test('all three calibration marks are visible on normal BLDC, with no popup', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    assert.match(live, /id="markRecovery" aria-labelledby=/);
    assert.ok(live.indexOf('id="markRecovery"') < live.indexOf('class="railWrap"'));
    assert.doesNotMatch(script, /\b(?:alert|confirm|prompt|showModal)\s*\(/);
    assert.deepEqual(tab.marks.map(button => button.textContent), ['Лівий край','Центр','Правий край']);
    assert.ok(tab.marks.every(button => !button.hidden && !button.disabled));
    assert.ok(tab.marks.every(button => !button.disabled));
    c.moving = true;
    tab.receive(tab.data);
    assert.ok(tab.marks.every(button => button.disabled));
    c.moving = false;
    tab.receive(tab.data);
    assert.ok(tab.marks.every(button => !button.disabled));
});

test('the run display uses A–D and the phase supplied by the controller', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    c.segment = { a: -4, b: -3, c: 2, d: 4, phase: 2, peakKmh: 5, ceilingKmh: 10 };
    tab.receive(tab.data);
    assert.equal(tab.item('activeSegment').hidden, false);
    assert.match(tab.item('activeSegment').textContent, /A -4\.000 м.*B -3\.000 м.*C 2\.000 м.*D 4\.000 м.*B–C.*10\.0 км\/год/);
    c.segment.phase = 3;
    tab.receive(tab.data);
    assert.match(tab.item('activeSegment').textContent, /C–D · сповільнення/);
    delete c.segment;
    tab.receive(tab.data);
    assert.equal(tab.item('activeSegment').hidden, true);
});

test('each light toggles independently and servo keeps its own command', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    c.localLedControl = true;
    c.ledMask = 0;
    tab.receive(tab.data);
    const modes = ['green','red','strobe'];
    const bits = [2,1,4];
    for (const [index,mode] of modes.entries()) {
        tab.leds[index].onclick();
        assert.deepEqual(tab.messages.at(-1), { type: 'light_toggle', carriage: 1, mode });
        c.ledMask ^= bits[index];
        tab.receive(tab.data);
        assert.equal(tab.leds[index]['aria-pressed'], 'true');
    }
    assert.deepEqual(tab.leds.map(button => button['aria-pressed']), ['true','true','true']);
    tab.leds[1].onclick();
    c.ledMask ^= bits[1];
    tab.receive(tab.data);
    assert.deepEqual(tab.leds.map(button => button['aria-pressed']), ['true','false','true']);
    assert.equal(tab.item('lightMute'), undefined);
    tab.item('servoToggle').onclick();
    assert.deepEqual(tab.messages.at(-1), { type: 'servo', carriage: 1, enabled: true });
});

test('local calibration sends one mark immediately but rejects stale or unsafe state', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    Object.assign(c, { position: -10, trackOverrun: true, ready: false });
    tab.receive(tab.data);
    const before = tab.messages.length;
    tab.marks[0].onclick();
    assert.equal(tab.messages.length, before+1);
    assert.equal(tab.item('markConfirmPanel').hidden, true);
    tab.advance(500);
    tab.marks[1].onclick();
    assert.equal(tab.messages.length, before+1);
    c.canZero=false;
    tab.receive(tab.data);
    tab.marks[2].onclick();
    assert.equal(tab.messages.length, before+1);
});

test('power telemetry appears above settings and distinguishes incoming readings from missing data', () => {
    const tab = browser();
    const c = tab.data.carriages[0];
    assert.ok(live.indexOf('id="telemetryDetails"') < live.indexOf('id="calibration"'));
    assert.equal((live.match(/id="telemetryDetails"/g) || []).length, 1);
    tab.item('telemetryDetails').open = true;
    Object.assign(c, { volts: 24.673, voltageMinMv: 23129, amps: 0.124, peakA: 5.729, peakClipped: true, charge: 66.7 });
    tab.data.uptimeMs += 250;
    tab.receive(tab.data);
    assert.equal(tab.item('liveV').textContent, '24.67');
    assert.equal(tab.item('liveMinV').textContent, '23.13');
    assert.equal(tab.item('liveA').textContent, '0.12');
    assert.equal(tab.item('livePeakA').textContent, '5.73+');
    assert.equal(tab.item('liveCharge').textContent, '67');
    assert.equal(tab.item('powerChartStatus').textContent, 'Останні 60 с');
    tab.advance(600);
    tab.tick(100);
    assert.equal(tab.item('livePeakA').textContent, '—');
    assert.match(tab.item('powerChartStatus').textContent, /офлайн/);
});
