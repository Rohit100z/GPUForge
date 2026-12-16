import { describe, test, expect, afterEach } from 'vitest'
import fs from 'node:fs'
import { render, screen, cleanup } from '@testing-library/react'
import userEvent from '@testing-library/user-event'
import { parse, csv, compatible, speed, readUpload } from '../src/data'
import { matches, value } from '../src/explore'
import { matrix, reduction, range, access } from '../src/model'
import { App } from '../src/main'
const native = (name: string) => fs.readFileSync('../benchmarks/data/' + name, 'utf8')
const text = native('phase6_matmul.json')
const records = parse(text, 'm.json')
const gpu = records.at(-1)!,
  cpu = records.find((r) => r.a === 'openmp')!
describe('native reports', () => {
  test('rejects invalid reports, unsupported versions and oversized files', async () => {
    expect(() => parse('{"schema_version":99}', 'x.json')).toThrow(/versions/)
    expect(() => parse(text.replace('"rows": 512', '"rows": -2'), 'x.json')).toThrow(/rows/)
    expect(() => parse('a,b\n1,2,3', 'x.csv')).toThrow(/CSV/)
    expect(() => parse(text, 'x.txt')).toThrow(/CSV/)
    await expect(readUpload(new File([new Uint8Array(4000001)], 'x.json'))).rejects.toThrow(/4 MB/)
  })
  test('loads actual pairs, preserves missing fields and quarantines historical profiling', () => {
    for (const id of [
      'phase3_size_128',
      'phase4_opencl_size_512',
      'phase5_tile_16_size_512',
      'phase6_sum',
    ]) {
      const [j, c] = ['json', 'csv'].map((ext) => parse(native(id + '.' + ext), 'x.' + ext).at(-1)!)
      expect(j.total?.mean_ms).toEqual(c.total?.mean_ms)
      if (j.v < 4) expect(c.total?.median_ms).toBeUndefined()
      if (j.v === 2) {
        expect(j.old).toBe(true)
        expect(j.compute).toBeNull()
        expect(j.kernel).toBeNull()
      }
    }
  })
  test('uses paired host totals and rejects unlike configurations', () => {
    expect(speed(cpu, gpu)).toBeCloseTo(3.6608, 4)
    expect(speed(cpu, { ...gpu, total: null })).toBeUndefined()
    expect(compatible(cpu, { ...gpu, c: { ...gpu.c, thread_count: 1 } })).toBe(false)
    expect(compatible(cpu, { ...gpu, m: { ...gpu.m, cpu_model: 'other' } })).toBe(false)
    expect(compatible(cpu, { ...gpu, valid: false })).toBe(false)
    expect(compatible(cpu, { ...gpu, backend: 'Fallback' })).toBe(false)
    expect(value(gpu, 'ratio', 'median_ms', [...records, records[0]])).toBeNull()
  })
  test('filters by workgroup, backend and hidden algorithm', () => {
    expect(records.filter((r) => matches(r, { group: '16 × 16', backend: 'GPU' }))).toEqual([gpu])
    expect(matches(cpu, { hide: 'openmp,ikj' })).toBe(false)
  })
  test('neutralizes spreadsheet formula fields', () => {
    expect(csv([{ name: ' =2+2' }])).toContain("' =2+2")
    expect(csv([{ name: '@cmd' }])).toContain("'@cmd")
  })
})
describe('models', () => {
  test('all padded tile shapes agree with serial products and exact operation counts', () => {
    for (const n of [3, 5, 8])
      for (const t of [1, 2, 3, 4]) {
        const m = matrix(n, t, matrix(n, t, 0).length)
        expect(m.count).toBe(n ** 3)
        m.output.forEach((v, i) =>
          expect(v).toBe(
            range(n).reduce((s, k) => s + m.a(Math.floor(i / n), k) * m.b(k, i % n), 0),
          ),
        )
      }
    expect(matrix(5, 2, 1).action).toMatch(/Barrier/)
    expect(matrix(5, 2, 2).count).toBe(4)
  })
  test('multiple reduction passes preserve odd sums and cache order matters', () => {
    for (const size of [3, 5, 19, 47])
      for (const g of [2, 4, 8])
        expect(reduction(size, g).at(-1)?.values).toEqual([
          range(size).reduce((s, i) => s + (i % 7) + 1, 0),
        ])
    expect(access(8, 'ijk').at(-1)!.misses).toBeGreaterThan(access(8, 'ikj').at(-1)!.misses)
  })
})
afterEach(cleanup)
test('overview presents paired results and links a selected workload', async () => {
  const data = JSON.parse(fs.readFileSync('public/manifest.json', 'utf8'))
  render(<App rows={data.flatMap((r: { rows: typeof records }) => r.rows)} />)
  expect(screen.getAllByText('3.66×').length).toBeGreaterThan(0)
  await userEvent.selectOptions(screen.getByLabelText('Featured workload'), 'sum')
  expect(screen.getAllByText('1.06×').length).toBeGreaterThan(0)
  expect(screen.getByRole('link', { name: 'Simulation Lab' }).getAttribute('href')).toBe('#/lab')
})
