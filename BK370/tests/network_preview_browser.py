from playwright.sync_api import sync_playwright
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',headless=True,args=['--no-sandbox'])
 for name in ['BK370_main_olive.html','BK370_logs_olive.html','BK370_calibration_speed.html']:
  for width in [320,390,720]:
   page=b.new_page(viewport={'width':width,'height':900});errors=[];page.on('pageerror',lambda e: errors.append(str(e)))
   page.set_content(ROOT.joinpath('previews',name).read_text());page.wait_for_timeout(1100)
   assert page.evaluate('document.documentElement.scrollWidth <= innerWidth+1'),(name,width)
   assert page.evaluate('getComputedStyle(document.body).backgroundColor')=='rgb(23, 29, 25)'
   if 'logs' in name:
    page.wait_for_function("document.querySelector('#netState').textContent.includes('180')",timeout=15000)
    assert page.locator('#netMetrics .netMetric').count()>=14
    assert '180' in page.locator('#netState').inner_text()
    assert 'втрачено' in page.locator('#netEvents').inner_text()
    with page.expect_download() as dl: page.locator('#netCsv').click()
    d=dl.value;assert len(Path(d.path()).read_text().splitlines())==181
   elif 'calibration_speed' in name:
    assert page.locator('#speed option').all_text_contents()==['1','2','5']
    assert page.locator('#speed').input_value()=='2'
    assert page.locator('#startM1,#startM2,#approachM1,#approachM2,#smooth,#balance').count()==0
   else:
    assert page.locator('#telemetryDetails > summary').inner_text()=='Телеметрія'
    assert page.locator('#balanceSpeedDiff').inner_text()=='0.10'
    assert page.locator('#balancePositionDiff').inner_text()=='0.00'
    assert page.locator('#balancePct,#startPwm,#risePct').count()==0
    assert page.locator('#calibration > .manual').count()==1
    assert page.locator('#speedControls [data-speed]').count()==5
    assert page.locator('#speedControls [data-speed]').all_text_contents()==['5','7,5','10','15','20']
    assert page.locator('#speedControls input, #percentSpeed, #metricSpeed').count()==0
    assert page.locator('#speedPresets').is_visible()
    assert page.locator('#speedPresets [aria-pressed="true"]').get_attribute('data-speed')=='5'
    assert page.locator('#speedPresets button').first.bounding_box()['height']>=44
    assert page.locator('#batteryPct1').inner_text()=='75%'
    assert page.locator('#batteryIcon1').evaluate('(e)=>getComputedStyle(e).backgroundColor')=='rgb(77, 124, 15)'
    assert page.locator('#batteryPct1').evaluate('(e)=>getComputedStyle(e).color')=='rgb(255, 255, 255)'
   assert not errors,(name,width,errors)
   print('PASS',name,width,'Olive, no overflow/errors')
   page.close()
 b.close()
