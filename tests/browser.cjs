const { chromium, firefox } = require('playwright');
const assert = require('node:assert/strict');
const [screen, elapsed, runnerX] = [0, 1, 2];
const [menu, playing, paused] = [0, 1, 2]; // Screen values in src/escape.cpp.

async function check(engine) {
  const browser = await engine.launch({headless: false});
  let step = 'load WebAssembly';
  try {
    const page = await browser.newPage({ viewport: { width: 1000, height: 640 } });
    const errors = [];
    page.on('pageerror', e => errors.push(e.message));
    page.on('console', msg => { if (msg.type() === 'error') errors.push(msg.text()); });
    await page.goto('http://127.0.0.1:4173/site/');
    await page.waitForFunction(() => typeof Module._readRunState === 'function' && document.querySelector('#status').hidden)
      .catch(error => {
        throw new Error(`Game failed to start. Browser errors: ${errors.join(' | ') || 'none reported'}`, { cause: error });
      });
    const canvas = page.locator('canvas');
    await canvas.focus();
    const waitForScreen = expected => page.waitForFunction(
      ([field, value]) => Module._readRunState(field) === value, [screen, expected]
    );
    const read = field => page.evaluate(field => Module._readRunState(field), field);
    const snapshot = () => page.evaluate(() =>
      [0, 1, 2, 3, 4, 5].map(field => Module._readRunState(field))
    );
    async function press(key, expected) {
      await page.keyboard.down(key);
      try {
        await waitForScreen(expected);
      } finally {
        await page.keyboard.up(key);
      }
    }
    await waitForScreen(menu);
    step = 'start with Enter';
    await press('Enter', playing);
    step = 'move with Right Arrow';
    const startX = await read(runnerX);
    await page.keyboard.down('ArrowRight');
    try {
      await page.waitForFunction(([field, x]) => Module._readRunState(field) > x, [runnerX, startX]);
    } finally {
      await page.keyboard.up('ArrowRight');
    }
    step = 'pause with P';
    await press('p', paused);
    step = 'keep positions and timer frozen';
    const frozen = await snapshot();
    await page.keyboard.down('ArrowRight');
    try {
      await page.waitForTimeout(250);
      assert.deepEqual(await snapshot(), frozen, 'Pause should freeze both actors and active time');
    } finally {
      await page.keyboard.up('ArrowRight');
    }
    step = 'resume with P';
    await press('p', playing);
    await page.waitForFunction(([field, time]) => Module._readRunState(field) > time, [elapsed, frozen[elapsed]]);
    step = 'pause when the window loses focus';
    await page.evaluate(() => window.dispatchEvent(new Event('blur')));
    await waitForScreen(paused);
    step = 'return to menu with Escape';
    await press('Escape', menu);
    step = 'verify canvas bounds and browser console';
    await page.setViewportSize({width: 820, height: 480});
    const bounds = await canvas.boundingBox();
    assert(bounds && bounds.width > 0 && bounds.height > 0 && bounds.width <= 820 && bounds.height <= 481);
    assert.deepEqual(errors, []);
    console.log(`PASS: ${engine.name()} loaded the game and verified movement, pause, resume, blur and canvas bounds.`);
  } catch (error) {
    throw new Error(`Failed to ${step}`, { cause: error });
  } finally { await browser.close(); }
}
(async () => {
  for (const engine of [chromium, firefox]) {
    try {
      await check(engine);
    } catch (error) {
      throw new Error(`${engine.name()} smoke test failed`, { cause: error });
    }
  }
})().catch(error => {
  console.error(error);
  process.exitCode = 1;
});
