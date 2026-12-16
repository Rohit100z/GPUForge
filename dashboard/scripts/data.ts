import fs from 'node:fs'
import { createHash } from 'node:crypto'
import { parse } from '../src/data.ts'
const path = '../benchmarks/data/',
  out = 'public/manifest.json'
const reports = fs
  .readdirSync(path)
  .filter((f) => /^phase[3456]_.*\.json$/.test(f))
  .sort()
  .map((file) => {
    const phase = file[5],
      raw = fs.readFileSync(path + file, 'utf8'),
      other = file.replace('.json', '.csv')
    const rows = parse(raw, file, phase),
      check = parse(fs.readFileSync(path + other, 'utf8'), other, phase)
    if (
      check.length !== rows.length ||
      rows.some(
        (r, i) =>
          r.a !== check[i].a ||
          r.status !== check[i].status ||
          r.compute?.mean_ms !== check[i].compute?.mean_ms ||
          r.total?.mean_ms !== check[i].total?.mean_ms ||
          r.job !== check[i].job ||
          r.size !== check[i].size,
      )
    )
      throw Error('Mismatched report pair ' + file)
    return { file, sha256: createHash('sha256').update(raw).digest('hex'), rows }
  })
if (!reports.length) throw Error('No reports')
const data = JSON.stringify(reports) + '\n'
if (process.argv.includes('--check')) {
  if (fs.readFileSync(out, 'utf8') !== data)
    throw Error('Stale dashboard manifest. Run npm run data')
} else {
  fs.mkdirSync('public', { recursive: true })
  fs.writeFileSync(out, data)
}
console.log(reports.length, 'reports,', reports.flatMap((r) => r.rows).length, 'rows verified')
