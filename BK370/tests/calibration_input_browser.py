from pathlib import Path
from playwright.sync_api import sync_playwright
root=Path(__file__).resolve().parents[1]
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
    page=browser.new_page(viewport={'width':390,'height':900})
    errors=[];page.on('pageerror',lambda err:errors.append(str(err)))
    page.set_content((root/'previews/BK370_calibration_speed.html').read_text())
    page.wait_for_function("document.querySelector('#metres').value==='50' && !document.querySelector('#metres').disabled")
    right=page.locator('[data-direction=right]')
    assert right.is_disabled()
    page.locator('#standReady').check()
    assert right.is_enabled()
    page.evaluate("window.confirm=()=>{throw new Error('Unexpected start confirmation')}")
    field=page.locator('#metres'); field.click();field.press('ControlOrMeta+a');field.press('1');page.wait_for_timeout(650)
    assert field.input_value()=='1',field.input_value()
    field.press('0');page.wait_for_timeout(650);assert field.input_value()=='10'
    field.press('0');page.wait_for_timeout(650);assert field.input_value()=='100'
    assert page.locator('[data-direction=right]').is_disabled()
    field.press('Enter');page.wait_for_function('demoUi.metres===100 && drafts.size===0 && pendingUi===0')
    assert field.input_value()=='100';assert page.locator('[data-direction=right]').is_enabled()
    page.locator('[data-direction=right]').click();page.wait_for_function('demoActive');assert page.evaluate('demoUi.units===1 && demoUi.metres===100')
    page.locator('#stop').click();page.wait_for_function('!active && !busy')
    # Reject a save: the local value survives polling and START remains blocked.
    page.evaluate('''window.originalFetch=window.fetch;window.fetch=async (url,opt)=>String(url).startsWith('/ui?')?{ok:false,json:async()=>({ui:{...demoUi},message:'test rejection'})}:window.originalFetch(url,opt)''')
    field.fill('5');field.press('Enter');page.wait_for_function('pendingUi===0 && drafts.size===1');page.wait_for_timeout(750)
    assert field.input_value()=='5' and page.locator('[data-direction=right]').is_disabled()
    page.evaluate('window.fetch=window.originalFetch');page.locator('#applyAmount').click();page.wait_for_function('demoUi.metres===5 && drafts.size===0 && pendingUi===0')
    assert field.input_value()=='5'
    right.click();page.wait_for_function('demoActive');assert page.evaluate('demoUi.metres===5')
    page.locator('#stop').click();page.wait_for_function('!active && !busy')
    assert not errors,errors
    # Repeat with turns, then verify the active unit is respected.
    page.locator('#units').select_option('turns');page.wait_for_function('demoUi.units===0 && pendingUi===0')
    turns=page.locator('#turns')
    turns.fill('0.01');turns.press('Enter')
    page.wait_for_function('demoUi.turns===0.01 && pendingUi===0 && drafts.size===0')
    page.wait_for_function("document.querySelector('#goal0').textContent==='4'")
    right.click();page.wait_for_function('demoActive')
    page.locator('#stop').click();page.wait_for_function('!active && !busy')
    turns.fill('1000000');page.wait_for_timeout(600);assert turns.input_value()=='1000000';turns.press('Enter');page.wait_for_function('demoUi.turns===1000000 && pendingUi===0 && drafts.size===0')
    assert page.locator('[data-direction=right]').is_enabled();assert not errors,errors
    print('PASS slow typing 100, polling, acknowledgement, rejected save/retry, exact metres start, turns entry')
    page.locator('#quickDirection').select_option('left')
    page.locator('[data-quick-motor="2"]').click()
    page.wait_for_function('demoActive && demoQuickMotor===2')
    assert page.evaluate('demoUi.turns===1000000 && demoUi.motors===3 && demoUi.speed===15')
    page.locator('#stop').click();page.wait_for_function('!active && !busy')
    page.wait_for_function("document.querySelector('#report').value.includes('mode=quick-one-turn')")
    assert not errors,errors
    browser.close()
