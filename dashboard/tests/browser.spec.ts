import { test as base, expect } from '@playwright/test'
import type { Page } from '@playwright/test'
import fs from 'node:fs'
const test = base.extend<{ monitor: void }>({
  monitor: [
    async ({ page }, use) => {
      const errors: string[] = []
      page.on('console', (m) => {
        if (m.type() === 'error') errors.push(m.text())
      })
      page.on('pageerror', (e) => errors.push(e.message))
      page.on('response', (r) => {
        if (r.status() >= 400) errors.push(r.url())
      })
      page.on('requestfailed', (r) => {
        if (r.failure()?.errorText !== 'net::ERR_ABORTED') errors.push(r.url())
      })
      await use()
      expect(errors).toEqual([])
    },
    { auto: true },
  ],
})
async function ready(page: Page) {
  await expect(page.locator('h1')).toBeVisible()
  await page.evaluate(() => document.fonts.ready)
  await expect
    .poll(() => page.evaluate(() => document.documentElement.scrollWidth <= window.innerWidth))
    .toBe(true)
}
async function shot(page: Page, name: string) {
  if (process.env.CAPTURE) {
    await page.waitForTimeout(520)
    await page.screenshot({ path: '../docs/screenshots/' + name + '.png' })
  }
}
test('filters, sorting, details, column visibility, zoom scale and view exports', async ({
  page,
}) => {
  await page.goto('/#/benchmarks?job=matmul')
  await ready(page)
  await expect(page.locator('tbody tr')).toHaveCount(8)
  await page.getByRole('button', { name: 'End to end (ms)' }).click()
  await expect(page.getByRole('columnheader', { name: 'End to end (ms)' })).toHaveAttribute(
    'aria-sort',
    /ascending|descending/,
  )
  const values = await page.locator('tbody tr td:nth-child(5)').allTextContents()
  expect(values.map(Number)).toEqual(
    values
      .map(Number)
      .sort((a, b) => (page.url() && Number(values[0]) < Number(values[1]) ? a - b : b - a)),
  )
  await page.getByRole('button', { name: 'More filters' }).click()
  await page.getByLabel('GPU tile').selectOption('16')
  await expect(page.locator('tbody tr')).toHaveCount(1)
  await page.locator('tbody button').first().click()
  await expect(page.getByText('Max absolute error')).toBeVisible()
  await page.getByText('Columns', { exact: true }).click()
  await page.getByLabel('Mode', { exact: true }).check()
  await page.getByText('Columns', { exact: true }).click()
  await page.getByLabel('Metric', { exact: true }).selectOption('kernel')
  await page.getByLabel('Statistic').selectOption('mean_ms')
  await page.getByRole('button', { name: 'Log scale' }).click()
  await expect(page).toHaveURL(/scale=log/)
  for (const name of ['JSON', 'CSV']) {
    const download = page.waitForEvent('download')
    await page.getByRole('button', { name, exact: true }).click()
    expect((await download).suggestedFilename()).toContain(name.toLowerCase())
  }
  await page.getByRole('button', { name: 'Reset' }).click()
  await expect(page.locator('tbody tr')).toHaveCount(32)
  await page.getByRole('combobox', { name: 'Backend', exact: true }).selectOption('CPU')
  await page.getByRole('combobox', { name: 'Algorithm', exact: true }).selectOption('opencl')
  await expect(page.getByText('No matching records')).toBeVisible()
})
test('command palette, navigation, uploads, local comparison and removal', async ({ page }) => {
  await page.goto('/')
  await ready(page)
  await page.keyboard.press('Control+k')
  await page.getByRole('combobox').fill('Simulation Lab')
  await page.keyboard.press('Enter')
  await expect(page.locator('h1')).toHaveText('Simulation Lab')
  await page.getByLabel('Select dataset').click()
  await page.getByRole('button', { name: /Phase 5/ }).click()
  await expect(page.locator('h1')).toHaveText('Benchmark Explorer')
  await page.getByLabel('Import file').click()
  const input = page.locator('input[type=file]')
  await input.setInputFiles({
    name: 'bad.json',
    mimeType: 'application/json',
    buffer: Buffer.from('{"schema_version":7}'),
  })
  await expect(page.getByRole('alert')).toContainText('versions')
  const file = '../benchmarks/data/phase6_sum.json'
  await input.setInputFiles(file)
  await expect(page.locator('h1')).toHaveText('Benchmark Explorer')
  await expect(page.locator('tbody tr')).toHaveCount(3)
  await page.getByLabel('Compatible reports').selectOption('6')
  await expect(page.locator('tbody tr')).toHaveCount(6)
  await page.getByRole('button', { name: 'Remove' }).click()
  await expect(page.locator('tbody tr')).toHaveCount(32)
  await page.getByLabel('Import file').click()
  const csv = fs.readFileSync('../benchmarks/data/phase4_opencl_size_512.csv', 'utf8')
  await page.locator('.drop').evaluate((el, contents) => {
    const transfer = new DataTransfer()
    transfer.items.add(new File([contents], 'history.csv'))
    el.dispatchEvent(new DragEvent('drop', { dataTransfer: transfer, bubbles: true }))
  }, csv)
  await expect(page.getByText(/Superseded event/)).toBeVisible()
})
test('documentation and downloads reference the same immutable source revision', async ({ page }) => {
  await page.goto('/#/docs?topic=install')
  const link = page.getByRole('link', { name: 'DASHBOARD.md' })
  const root = 'https://github.com/Rohit100z/GPUForge'
  const revision = (await link.getAttribute('href'))?.split('/blob/')[1]?.split('/')[0]
  expect(revision).toMatch(/^[a-f0-9]{40}$/)
  const expected = process.env.VERCEL_GIT_COMMIT_SHA || process.env.GITHUB_SHA
  if (expected) expect(revision).toBe(expected)
  await expect(link).toHaveAttribute('href', root + '/blob/' + revision + '/docs/DASHBOARD.md')
  await expect(page.locator('code').last()).toContainText('git checkout ' + revision)
  await page.goto('/#/downloads')
  const assets = page.locator('main a[href*="/releases/download/"]')
  await expect(assets).toHaveCount(4)
  for (const suffix of ['Windows-AMD64.zip', 'Linux-x86_64.tar.gz']) {
    const archive = root + '/releases/download/v1.0.0/GPUForge-1.0.0-' + suffix
    for (const href of [archive, archive + '.sha256']) {
      await expect(page.locator('main a[href="' + href + '"]')).toBeVisible()
    }
  }
  await expect(page.getByRole('link', { name: 'Original CSV and JSON reports' })).toHaveAttribute(
    'href',
    root + '/tree/' + revision + '/benchmarks/data',
  )
})

test('all models and data views respond', async ({ page }) => {
  await page.goto('/#/lab')
  await ready(page)
  for (const name of [
    'GPU tiling',
    'Matrix product',
    'Memory hierarchy',
    'Workgroups',
    'Reduction',
    'CPU cache',
  ]) {
    await page.getByRole('button', { name, exact: true }).click()
    await page.getByRole('button', { name: 'Step', exact: true }).click()
    await expect(page.getByLabel('Stage', { exact: true })).toHaveValue('1')
    await page.getByLabel('Speed', { exact: true }).selectOption('4')
    await page.getByRole('button', { name: 'Play', exact: true }).click()
    await expect.poll(() => page.getByLabel('Stage', { exact: true }).inputValue()).not.toBe('1')
    await page.getByRole('button', { name: 'Pause', exact: true }).click()
    await page.getByRole('button', { name: 'Reset', exact: true }).click()
  }
  await page.goto('/#/workloads?job=grayscale')
  for (const name of ['Sobel edges', 'Box blur', 'Grayscale']) {
    await page.getByRole('button', { name, exact: true }).click()
    await page.getByRole('slider').press('ArrowLeft')
    await expect(page.locator('canvas')).toBeVisible()
  }
  await page.goto('/#/kernels')
  await page.getByLabel('Scaling metric').selectOption('GFLOPS')
  await page.getByLabel('Tile', { exact: true }).selectOption('16')
  await page.getByLabel('Matrix size').selectOption('512')
  await expect(page.locator('canvas')).toHaveCount(3)
  await page.goto('/#/architecture')
  await page.getByRole('button', { name: 'CPU', exact: true }).click()
  await page.locator('.react-flow__node').filter({ hasText: 'Kernel execution' }).click()
  await expect(page.getByText(/Dispatches work/)).toBeVisible()
  await page.goto('/#/docs')
  await page.getByRole('button', { name: 'CLI and exports' }).click()
  await expect(page.locator('code').last()).toContainText('sobel')
  await page.getByRole('button', { name: 'Copy command' }).click()
  await expect(page.getByRole('status')).toHaveText(/Copied|Select the text/)
  await page.goto('/#/lab?model=tiling')
  await page.getByLabel('Matrix side').selectOption('7')
  await page.getByLabel('Execution').selectOption('3')
  await page.getByLabel('Stage', { exact: true }).press('End')
  await expect(page.getByText(/343 \/ 343 useful/)).toBeVisible()
})
for (const [width, height, slug] of [
  [1440, 900, 'overview'],
  [1280, 800, 'benchmarks?job=matmul'],
  [768, 1024, 'lab'],
  [390, 844, 'overview'],
] as const) {
  test('responsive ' + width, async ({ page }) => {
    await page.setViewportSize({ width, height })
    await page.emulateMedia({ reducedMotion: 'reduce' })
    await page.goto('/#/' + slug)
    await ready(page)
    await shot(page, slug.split('?')[0] + '-' + width)
    if (width === 1440 && process.env.CAPTURE)
      await page.screenshot({
        path: 'public/preview.png',
        clip: { x: 0, y: 0, width: 1440, height: 756 },
      })
    if (width <= 768) {
      for (const name of [
        'Hardware',
        'Benchmark Explorer',
        'Kernel Analysis',
        'Workload Explorer',
        'Simulation Lab',
        'Architecture',
        'Documentation',
        'Downloads',
      ]) {
        await page.getByRole('button', { name: 'Open navigation' }).click()
        await page.getByRole('dialog').getByRole('link', { name, exact: true }).click()
        await expect(page.locator('h1')).toHaveText(name)
        await ready(page)
      }
    } else {
      await page.getByRole('button', { name: 'Toggle sidebar' }).click()
      await expect(page.locator('.shell')).toHaveClass(/compact/)
    }
  })
}
