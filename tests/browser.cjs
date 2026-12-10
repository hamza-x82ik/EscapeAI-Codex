const { chromium, firefox } = require('playwright');
const assert = require('node:assert/strict');

async function check(engine) {
  const browser = await engine.launch({headless: false});
  try {
    const page = await browser.newPage({ viewport: { width: 1000, height: 640 } });
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    page.on('console', msg => { if (msg.type() === 'error') errors.push(msg.text()); });
    await page.goto('http://127.0.0.1:4173/site/');
    await page.waitForFunction(() => typeof Module._suspendRun === 'function' && document.querySelector('#status').hidden);
    const canvas = page.locator('canvas');
    await canvas.focus();
    async function press(key) {
      await page.keyboard.down(key);
      await page.waitForTimeout(100);
      await page.keyboard.up(key);
    }
    const frame = async () => {
      await page.waitForTimeout(120);
      return canvas.screenshot();
    };
    const menu = await frame();
    await press('Enter');
    const arena = await frame();
    assert(!arena.equals(menu), 'Enter should open the facility');
    await page.keyboard.down('ArrowRight');
    await page.waitForTimeout(250);
    await page.keyboard.up('ArrowRight');
    await press('p');
    const paused = await frame();
    assert(!paused.equals(arena), 'Pause should display the overlay');
    assert(paused.equals(await frame()), 'Paused screen should stay still');
    await press('p');
    assert(!paused.equals(await frame()), 'Resume should close the overlay');
    await page.evaluate(() => window.dispatchEvent(new Event('blur')));
    await frame();
    await press('Escape');
    await page.setViewportSize({width: 820, height: 480});
    const bounds = await canvas.boundingBox();
    assert(bounds.width <= 820 && bounds.height <= 481);
    assert.deepEqual(errors, []);
  } finally { await browser.close(); }
}
(async () => { await check(chromium); await check(firefox); })().catch(e => {console.error(e); process.exitCode=1;});
