"""Run with Python Playwright and installed Chrome. All telemetry stays in the page."""
from pathlib import Path
import json

from playwright.sync_api import expect, sync_playwright

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / ".pio" / "audit"
OUT.mkdir(parents=True, exist_ok=True)
ui = (ROOT / "src/WebUi.h").read_text(encoding="utf-8")
html = ui[ui.index("<!DOCTYPE"):ui.rindex(')HTML"')]
html = html.replace("__SINGLE__", "true").replace("__SHARED__", "false").replace("__MIXED_GAN__", "false")
preview = (ROOT / "previews/BLDC_Fold.html").read_text(encoding="utf-8")
fixture = preview[preview.index("const simDefaults="):preview.index("ws={readyState:1")]
mock = fixture + """
window.sent = [];
window.sample = structuredClone(demoState);
window.emitState = () => {
    if (window.socket?.readyState !== 1 || !socket.onmessage) return;
    sample.uptimeMs += 100;
    socket.onmessage({data: JSON.stringify(sample)});
};
window.inject = patch => {
    sample = structuredClone(demoState);
    Object.assign(sample.carriages[0], patch);
    emitState();
};
window.WebSocket = class {
    static OPEN = 1;
    constructor() {
        window.socket = this;
        this.readyState = 1;
        setTimeout(() => { this.onopen?.(); emitState(); }, 0);
    }
    send(data) { sent.push(JSON.parse(data)); }
    close() {
        if (this.readyState === 3) return;
        this.readyState = 3;
        this.onclose?.({code: 1006});
    }
};
setInterval(emitState, 100);
"""

# Message fragment, telemetry overrides, and whether the physical reference must be renewed.
CASES = {
    "TargetNotReached": ("Не досягнуто точки", dict(fault="TargetNotReached", targetNotReached=True), False),
    "NoFeedback": ("Немає приросту", dict(fault="Немає приросту енкодера"), True),
    "EncoderRead": ("Помилка читання", dict(fault="Помилка читання енкодера"), True),
    "Reversed": ("протилежний", dict(fault="Енкодер рахує в протилежний бік"), True),
    "TrackOverrun": ("TrackOverrun", dict(fault="TrackOverrun", trackOverrun=True, position=-5.127,
                                           trackMinM=-5, trackMaxM=5), True),
    "overcurrent": ("Matek", dict(overCurrent=True, tripAmps=9.7), False),
    "timeout": ("тайм-аут", dict(fault="DShot", dshotFault="DShot: тайм-аут оновлення команди"), False),
    "supply": ("захист живлення", dict(locked=True), False),
    "limit": ("Кінцевик", dict(limitMask=1, limitsEnabled=True), False),
    "endpoint": ("не досягнуто", dict(endpointWarning=True), False),
}


def run(page, label):
    errors = []
    page.on("pageerror", lambda exc: errors.append(str(exc)))
    page.on("dialog", lambda dialog: (errors.append(dialog.message), dialog.dismiss()))
    page.add_init_script(mock)
    page.route("**/*", lambda route: route.fulfill(content_type="text/html", body=html))
    page.goto("http://bldc.test/")
    reset = page.locator("#recoveryReset")
    message = page.locator(".fold-alerts")
    result = page.locator("#faultResetResult")
    mark = page.locator('[data-recovery-mark="0"]')
    actions = page.locator("#recoveryActions")
    expect(page.locator("#status")).to_have_text("Сайт онлайн")
    expect(actions).to_be_hidden()
    expect(reset).to_be_hidden()
    expect(mark).to_be_visible()
    results = ["normal"]

    def inject(**patch):
        page.evaluate("patch => inject(patch)", patch)

    def shot(name):
        page.screenshot(path=OUT / f"{label}-{name}.png", full_page=True)

    def commands():
        return page.evaluate("sent.filter(m => !['heartbeat','ui_panel'].includes(m.type))")

    def click_reset():
        previous = commands()
        reset.click(timeout=2000)
        assert commands() == previous + [{"type": "fault_reset", "carriage": 1}]

    def blocked():
        expect(reset).to_be_visible()
        expect(reset).to_be_disabled()
        reset.scroll_into_view_if_needed()
        box = reset.bounding_box()
        previous = commands()
        page.mouse.click(box["x"] + box["width"]/2, box["y"] + box["height"]/2)
        assert commands() == previous

    for name, (text, fields, lost) in CASES.items():
        state = dict(ready=False, position=1.125, localResetReady=True, recenterRequired=lost,
                     canZero=name == "TrackOverrun", centered=not lost or name == "TrackOverrun")
        state.update(fields)
        for attempt in range(2):
            inject(**state)
            expect(message).to_contain_text(text)
            expect(actions).to_be_visible()
            expect(reset).to_be_visible()
            expect(reset).to_be_enabled()
            if name == "TrackOverrun":
                expect(page.locator("#trackOverrun")).to_contain_text("0.127 м")
            if not attempt and name in ("TargetNotReached", "TrackOverrun", "overcurrent"):
                shot(name)
            click_reset()
            expect(reset).to_be_visible()
            if not attempt:
                inject(**state, faultResetResult="Скидання відхилено")
                expect(result).to_contain_text("відхилено")
                expect(message).to_contain_text(text)
                click_reset()
            if name == "TrackOverrun":
                inject(**state, faultResetResult="Потрібна нова мітка")
                expect(reset).to_be_visible()
                expect(result).to_contain_text("нова мітка")
            else:
                inject(position=1.125, centered=not lost, ready=True, faultResetResult="Скидання виконано")
                expect(reset).to_be_hidden()
                expect(result).to_contain_text("виконано")
            if lost:
                expect(page.locator("#stop")).to_be_disabled()
                expect(mark).to_be_visible()
                expect(mark).to_be_enabled()
                previous = commands()
                mark.click()
                assert commands() == previous + [{"type": "zero", "carriage": 1, "mark": 0, "verified": True}]
                inject()
                expect(page.locator("#pos")).to_have_text("0.000 м")
            else:
                expect(page.locator("#pos")).to_have_text("1.125 м")
            expect(actions).to_be_hidden()
            expect(page.locator("#driveFault")).to_be_hidden()
        results.append(name)

    for name, fields in {
        "moving": dict(moving=True, outputPwm=100),
        "servo": dict(servoEnabled=True),
        "criticalPower": dict(batteryCritical=True),
        "openNC": dict(limitMask=1, limitOpen=True),
        "timeoutNoProof": dict(dshotFault="DShot: тайм-аут", localResetReady=False),
        "RMT": dict(dshotFault="RMT: потрібен перезапуск", resetBlocked=True),
    }.items():
        inject(fault="Захист", ready=False, canZero=False, **fields)
        expect(page.locator("#driveFault")).to_be_visible()
        blocked()
        if name == "RMT":
            expect(message).to_contain_text("перезапуск")
            shot(name)
        inject()
        expect(reset).to_be_hidden()
        results.append(name)

    inject(fault="Зупинка", ready=False)
    page.evaluate("socket.close()")
    expect(page.locator("#noConnection")).to_be_visible()
    expect(reset).to_be_disabled()
    expect(page.locator("#noConnection")).to_be_hidden(timeout=4000)
    expect(reset).to_be_enabled()
    click_reset()
    inject()
    expect(reset).to_be_hidden()
    results.append("reconnect")
    assert not errors, errors
    assert all(m["type"] in ("fault_reset", "zero") for m in commands())
    return dict(viewport=page.viewport_size, passed=results, commands=len(commands()))


if __name__ == "__main__":
    with sync_playwright() as playwright:
        browser = playwright.chromium.launch(channel="chrome", headless=True)
        report = {"chromium": browser.version}
        for label, width, height in [("desktop", 1920, 1080), ("mobile", 390, 844)]:
            page = browser.new_page(viewport={"width": width, "height": height}, is_mobile=label == "mobile")
            report[label] = run(page, label)
            page.close()
        browser.close()
        output = json.dumps(report, indent=2)
        (OUT / "browser-results.json").write_text(output, encoding="utf-8")
        print(output)
