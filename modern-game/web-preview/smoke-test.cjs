const { chromium } = require("/tmp/aerobiz-playwright/node_modules/playwright");
const assert = require("node:assert/strict");

(async () => {
  const browser = await chromium.launch({ headless: true });
  const page = await browser.newPage({ viewport: { width: 1280, height: 800 } });
  const errors = [];
  page.on("pageerror", error => errors.push(error.message));
  await page.goto("http://127.0.0.1:8000", { waitUntil: "networkidle" });
  await page.screenshot({ path: "artifacts/aerobiz-desktop.png", fullPage: true });
  assert.equal(await page.locator(".city").count(), 12, "地圖應顯示 12 座城市");

  await page.locator('.city[data-id="LON"]').click();
  await page.locator("#setOrigin").click();
  await page.locator('.city[data-id="NYC"]').click();
  await page.locator("#createRoute").click();
  assert.match(await page.locator("#toast").textContent(), /沒有可用且航程足夠的飛機/, "超出現有機隊航程時應拒絕開航線");
  await page.locator('.city[data-id="PAR"]').click();
  await page.locator("#createRoute").click();
  await page.getByRole("button", { name: "航線管理" }).click();
  assert.equal(await page.locator(".item").count(), 2, "新增航線後應有兩條航線");
  assert.match(await page.locator(".item").nth(1).textContent(), /波音 737-200/, "新航線應指派可用的 737");
  assert.match(await page.locator(".item").nth(1).textContent(), /km/, "航線應顯示實際距離");

  await page.locator("#nextQuarter").click();
  assert.match(await page.locator("#period").textContent(), /Q2/, "季度應前進到 Q2");
  const cashBeforeReload = await page.locator("#cash").textContent();
  await page.reload({ waitUntil: "networkidle" });
  assert.match(await page.locator("#period").textContent(), /Q2/, "重新載入後季度應保留");
  assert.equal(await page.locator("#cash").textContent(), cashBeforeReload, "重新載入後資金應保留");
  assert.equal(await page.locator(".city").count(), 12);

  const mobile = await browser.newPage({ viewport: { width: 390, height: 844 }, isMobile: true, hasTouch: true });
  await mobile.goto("http://127.0.0.1:8000", { waitUntil: "networkidle" });
  await mobile.screenshot({ path: "artifacts/aerobiz-mobile.png", fullPage: true });
  const mapBox = await mobile.locator("#mapbox").boundingBox();
  const sideBox = await mobile.locator("#side").boundingBox();
  assert.ok(mapBox && sideBox && sideBox.y >= mapBox.y + mapBox.height - 2, "手機直向應將操作面板放在地圖下方");
  const titleBox = await mobile.locator("#sideTitle").boundingBox();
  const infoBox = await mobile.locator("#info").boundingBox();
  assert.ok(titleBox && infoBox && titleBox.y < infoBox.y, "手機直向城市情報標題應位於資訊卡上方");
  assert.ok(await mobile.locator("header").evaluate(el => el.scrollWidth <= el.clientWidth + 1), "手機頁首不可產生水平溢出");
  assert.deepEqual(errors, [], "頁面不可出現 JavaScript 執行錯誤");

  await browser.close();
  console.log("Browser smoke test passed: map, route creation, quarter settlement, autosave, mobile layout.");
})().catch(error => { console.error(error); process.exit(1); });
