const { chromium } = require("/tmp/aerobiz-playwright/node_modules/playwright");
const assert = require("node:assert/strict");

(async () => {
  const browser = await chromium.launch({ headless: true });
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 } });
  const errors = [];
  page.on("pageerror", error => errors.push(error.message));
  await page.goto("http://127.0.0.1:8000", { waitUntil: "networkidle" });
  const mapBounds = await page.locator("#map").boundingBox();
  assert.ok(mapBounds, "地圖應可顯示");
  await page.mouse.move(mapBounds.x + 80, mapBounds.y + 80);
  assert.equal(await page.locator("#gameCursor").evaluate(el => el.style.display), "block", "滑鼠移動時應顯示遊戲游標");
  await page.screenshot({ path: "artifacts/aerobiz-desktop.png", fullPage: true });

  assert.equal(await page.locator(".city").count(), 16, "亞洲地圖應顯示 16 座獨立城市");
  await page.locator('.city[data-city="Tokyo"]').click();
  assert.match(await page.locator("#toast").textContent(), /起點/);
  await page.locator('.city[data-city="Taipei"]').click();
  assert.match(await page.locator("#toast").textContent(), /航線/);
  await page.locator('[data-cmd="route"]').click();
  assert.equal(await page.locator("#routeCount").textContent(), "1", "應建立一條航線");
  assert.equal(await page.locator("#planeCount").textContent(), "1", "航線應配置一架飛機");
  assert.equal(await page.locator("#routes path").count(), 1, "地圖應顯示航線");
  assert.equal(await page.locator("#planes text").count(), 1, "地圖應顯示飛機動畫");
  await page.locator("#routeCount").click();
  assert.match(await page.locator("#panelTitle").textContent(), /航線管理/, "航線數字應可開啟航線管理");
  await page.locator("#closePanel").click();
  await page.locator(".plane").click({ force: true });
  assert.match(await page.locator("#panelTitle").textContent(), /航班資訊/, "點擊飛機應顯示航班資訊");
  await page.locator("#closePanel").click();

  await page.locator('[data-cmd="next"]').click();
  assert.match(await page.locator("#date").textContent(), /第二季/, "下一回應推進季度");
  await page.locator('[data-cmd="save"]').click();
  await page.reload({ waitUntil: "networkidle" });
  assert.equal(await page.locator("#routeCount").textContent(), "1", "重新載入後航線應保留");
  assert.match(await page.locator("#date").textContent(), /第二季/, "重新載入後日期應保留");

  const mobile = await browser.newPage({ viewport: { width: 390, height: 844 }, isMobile: true, hasTouch: true });
  await mobile.goto("http://127.0.0.1:8000", { waitUntil: "networkidle" });
  await mobile.screenshot({ path: "artifacts/aerobiz-mobile.png", fullPage: true });
  const gameBox = await mobile.locator("#game").boundingBox();
  const mapBox = await mobile.locator("#map-wrap").boundingBox();
  const bottomBox = await mobile.locator("#bottom").boundingBox();
  assert.ok(gameBox && mapBox && bottomBox && bottomBox.y >= mapBox.y + mapBox.height - 1, "手機版應將指令面板配置在地圖下方");
  assert.ok(await mobile.locator("body").evaluate(el => el.scrollWidth <= window.innerWidth + 1), "手機版不可出現水平溢出");
  assert.deepEqual(errors, [], "頁面不可出現 JavaScript 執行錯誤");
  await browser.close();
  console.log("Browser smoke test passed: cities, route creation, aircraft animation, next turn, save/load, mobile layout.");
})().catch(error => { console.error(error); process.exit(1); });
