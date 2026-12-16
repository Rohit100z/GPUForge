import { z } from 'zod'
import Papa from 'papaparse'

// Avoid Zod's dynamic-code probe under the production Content Security Policy.
z.config({ jitless: true })

export const jobs = {
  matmul: 'Matrix multiplication',
  'vector-add': 'Vector addition',
  'vector-multiply': 'Vector multiplication',
  'dot-product': 'Dot product',
  sum: 'Sum reduction',
  transpose: 'Matrix transpose',
  grayscale: 'Grayscale',
  'box-blur': 'Box blur',
  sobel: 'Sobel edges',
}
export type Job = keyof typeof jobs
export const names: Record<string, string> = {
  naive: 'Serial',
  ikj: 'i-k-j',
  tiled: 'CPU tiled',
  parallel: 'Threads',
  simd: 'SSE2',
  openmp: 'OpenMP',
  opencl: 'OpenCL',
  opencl_tiled: 'OpenCL tiled',
}
export const phaseLabels: Record<string, string> = {
  '6': 'Phase 6 · Workloads',
  '5': 'Phase 5 · GPU tuning',
  '4': 'Phase 4 · Historical GPU',
  '3': 'Phase 3 · Historical CPU',
}
const num = z.number().nonnegative(),
  positive = z.number().int().positive(),
  text = z.string().trim().min(1).max(240),
  optional = num.nullish()
const stats = z
  .object({
    mean_ms: num,
    median_ms: optional,
    minimum_ms: optional,
    maximum_ms: optional,
    standard_deviation_ms: optional,
    sample_count: positive.optional(),
  })
  .refine(
    (s) =>
      (s.minimum_ms ?? 0) <= s.mean_ms &&
      s.mean_ms <= (s.maximum_ms ?? Infinity) &&
      (s.median_ms == null ||
        ((s.minimum_ms ?? 0) <= s.median_ms && s.median_ms <= (s.maximum_ms ?? Infinity))),
    'Inconsistent timing range',
  )
const schema = z.object({
  schema_version: z.union([z.literal(1), z.literal(2), z.literal(3), z.literal(4)]),
  metadata: z.object({
    cpu_model: text.nullish(),
    compiler: text,
    compiler_version: text,
    git_commit: text.nullish(),
    operating_system: text,
    timestamp_utc: text,
    build_configuration: text,
    gpuforge_version: text,
    logical_cpu_count: positive.nullish(),
  }),
  configuration: z.object({
    workload: z.enum(Object.keys(jobs) as [Job, ...Job[]]),
    rows: positive,
    inner: positive,
    cols: positive,
    thread_count: positive,
    tile_size: positive,
    seed: z.number().int().nonnegative(),
    repetitions: positive,
    warmup_iterations: z.number().int().nonnegative(),
    absolute_tolerance: num,
    relative_tolerance: num,
    tune_opencl_workgroup: z.boolean().optional(),
    reuse_opencl_buffers: z.boolean().optional(),
  }),
  results: z
    .array(
      z.object({
        algorithm: z.enum(Object.keys(names) as [string, ...string[]]),
        execution_mode: text,
        available: z.boolean(),
        unavailable_reason: text.nullish(),
        validation: z.object({
          status: z.enum(['passed', 'failed', 'not_run']),
          dimensions_match: z.boolean(),
          contains_non_finite: z.boolean(),
          maximum_absolute_error: optional,
          mean_squared_error: optional,
          maximum_relative_error: optional,
          elements_compared: num,
        }),
        gpu_reference_validation: z.object({ status: text }).nullish(),
        gpu_configuration: z
          .object({
            device_name: text,
            driver_version: text,
            device_version: text,
            global_memory_bytes: num,
            maximum_allocation_bytes: num,
            local_memory_bytes: num,
            device_max_work_group_size: num,
            tile_size: num,
            local_work_size: z.tuple([num, num]),
            global_work_size: z.tuple([num, num]),
            kernel_max_work_group_size: optional,
            kernel_preferred_work_group_size_multiple: optional,
            required_local_memory_bytes: optional,
            program_build_ms: optional,
            tuning_ms: optional,
            buffers_reused: z.boolean().optional(),
          })
          .nullish(),
        timing: z
          .object({
            computation: stats,
            end_to_end: stats,
            initialization_ms: optional,
            opencl_kernel: stats.nullish(),
            opencl_operation_end_to_end: stats.nullish(),
            opencl_host_to_device: stats.nullish(),
            opencl_device_to_host: stats.nullish(),
          })
          .nullish(),
        gflops: optional,
        effective_gb_per_second: optional,
        million_items_per_second: optional,
      }),
    )
    .min(1)
    .max(2500),
})
type Report = z.infer<typeof schema>
function normalize(report: Report, source: string, phase: string) {
  const { metadata: m, configuration: c, schema_version: v } = report
  if ((v === 4) === (c.workload === 'matmul')) throw Error('Workload does not match schema')
  if (!Number.isSafeInteger(c.rows * c.cols * c.inner)) throw Error('Invalid dimensions')
  const vector = ['vector-add', 'vector-multiply', 'dot-product', 'sum'].includes(c.workload)
  if (vector && c.rows !== 1) throw Error('Vectors must have one row')
  return report.results.map((r) => {
    const a = r.algorithm,
      fallback = /fallback/i.test(r.execution_mode)
    const gpu = a.startsWith('opencl') && !fallback,
      g = r.gpu_configuration,
      t = r.timing
    const passed = r.validation.status === 'passed'
    if (
      passed &&
      (!r.available ||
        r.validation.elements_compared !==
          (c.workload === 'dot-product' || c.workload === 'sum' ? 1 : c.rows * c.cols) ||
        !t ||
        !r.validation.dimensions_match ||
        r.validation.contains_non_finite ||
        r.validation.maximum_absolute_error == null ||
        r.gpu_reference_validation?.status === 'failed' ||
        t.computation.sample_count !== c.repetitions)
    )
      throw Error('Incomplete or inconsistent validation')
    if ((v === 1 && gpu) || (v === 4 && !['parallel', 'naive', 'opencl'].includes(a)))
      throw Error('Incompatible algorithm')
    const historical =
      v === 2 ||
      m.git_commit?.startsWith('b16da4e') ||
      (v === 3 && (!m.git_commit || m.git_commit === 'unknown'))
    const old = Boolean(gpu && historical)
    const size = vector
      ? String(c.cols)
      : [c.rows, ...(c.workload === 'matmul' && c.inner !== c.cols ? [c.inner] : []), c.cols].join(
          ' × ',
        )
    return {
      source,
      phase,
      v,
      m,
      c,
      a,
      g,
      mode: r.execution_mode,
      available: r.available,
      reason: r.unavailable_reason,
      status: r.validation.status,
      error: r.validation.maximum_absolute_error,
      validation: r.validation,
      job: c.workload,
      size,
      backend: !r.available ? 'Unavailable' : fallback ? 'Fallback' : gpu ? 'GPU' : 'CPU',
      device: gpu ? (g?.device_name ?? 'Unrecorded GPU') : (m.cpu_model ?? 'Unrecorded CPU'),
      tile: g?.tile_size || undefined,
      group: g?.local_work_size?.[0] ? g.local_work_size.join(' × ') : undefined,
      old,
      valid: passed,
      compute: passed && !old ? t?.computation : null,
      total: passed ? t?.end_to_end : null,
      kernel: passed && gpu && !old ? t?.opencl_kernel : null,
      write: passed && gpu && !old ? t?.opencl_host_to_device : null,
      read: passed && gpu && !old ? t?.opencl_device_to_host : null,
      operation: passed && gpu && !old ? t?.opencl_operation_end_to_end : null,
      flops: passed && !old && !['transpose', 'sobel'].includes(c.workload) ? r.gflops : null,
      bandwidth: passed ? r.effective_gb_per_second : null,
      rate: passed ? r.million_items_per_second : null,
    }
  })
}
export type Row = ReturnType<typeof normalize>[number]
export function compatible(a: Row, b: Row) {
  return (
    a.valid &&
    b.valid &&
    a.backend !== 'Fallback' &&
    b.backend !== 'Fallback' &&
    !a.old &&
    !b.old &&
    a.v === b.v &&
    JSON.stringify(a.c) === JSON.stringify(b.c) &&
    ['cpu_model', 'compiler', 'compiler_version', 'build_configuration', 'operating_system'].every(
      (k) => a.m[k as keyof Row['m']] === b.m[k as keyof Row['m']],
    ) &&
    !!a.m.cpu_model &&
    (a.backend !== 'GPU' ||
      b.backend !== 'GPU' ||
      (!!a.g &&
        a.g.device_name === b.g?.device_name &&
        a.g.driver_version === b.g.driver_version &&
        a.tile === b.tile &&
        a.group === b.group))
  )
}
export function speed(a: Row, b: Row, stat: 'mean_ms' | 'median_ms' = 'median_ms') {
  const x = a.total?.[stat],
    y = b.total?.[stat]
  return compatible(a, b) && x && y ? x / y : undefined
}
function parseReport(raw: unknown, source: string, phase: string) {
  const result = schema.safeParse(raw)
  if (!result.success) {
    const e = result.error.issues[0]
    throw Error(
      e.path.join('.') +
        ': ' +
        (e.path[0] === 'schema_version' ? 'only versions 1–4 are supported' : e.message),
    )
  }
  return normalize(result.data, source, phase)
}
function fromCSV(data: string, source: string, phase: string) {
  if (data.split('\n', 2600).length >= 2600 || data.split(',', 250001).length > 250000)
    throw Error('CSV exceeds row or field limit')
  const table = Papa.parse<Record<string, string>>(data, {
    header: true,
    delimiter: ',',
    skipEmptyLines: 'greedy',
  })
  if (
    !table.data.length ||
    table.data.length > 2500 ||
    table.errors.length ||
    Object.keys(table.meta.renamedHeaders ?? {}).length
  )
    throw Error('Malformed CSV or too many records')
  return table.data.flatMap((r, index) => {
    const n = (key: string) => (r[key]?.trim() ? Number(r[key]) : undefined)
    const bool = (key: string) =>
      r[key] === 'true' ? true : r[key] === 'false' ? false : r[key] || undefined
    const stat = (prefix: string) =>
      n(prefix + '_mean_ms') == null
        ? null
        : {
            mean_ms: n(prefix + '_mean_ms'),
            median_ms: n(prefix + '_median_ms'),
            minimum_ms: n(prefix + '_minimum_ms'),
            maximum_ms: n(prefix + '_maximum_ms'),
            standard_deviation_ms: n(prefix + '_standard_deviation_ms'),
            sample_count: n(prefix + '_sample_count'),
          }
    const fields = (keys: string) => Object.fromEntries(keys.split(' ').map((k) => [k, n(k)]))
    try {
      return parseReport(
        {
          schema_version: n('schema_version'),
          metadata: { ...r, logical_cpu_count: n('logical_cpu_count') },
          configuration: {
            workload: r.workload,
            ...fields(
              'rows inner cols seed thread_count tile_size repetitions warmup_iterations absolute_tolerance relative_tolerance',
            ),
            tune_opencl_workgroup: bool('tune_opencl_workgroup'),
            reuse_opencl_buffers: bool('reuse_opencl_buffers'),
          },
          results: [
            {
              ...r,
              available: bool('available'),
              unavailable_reason: r.unavailable_reason || null,
              ...fields('gflops effective_gb_per_second million_items_per_second'),
              validation: {
                status: r.validation_status,
                dimensions_match: bool('dimensions_match'),
                contains_non_finite: bool('contains_non_finite'),
                ...fields(
                  'maximum_absolute_error maximum_relative_error mean_squared_error elements_compared',
                ),
              },
              gpu_reference_validation: r.gpu_reference_validation_status
                ? { status: r.gpu_reference_validation_status }
                : null,
              timing: stat('computation')
                ? {
                    computation: stat('computation'),
                    end_to_end: stat('end_to_end'),
                    opencl_kernel: stat('opencl_kernel'),
                    opencl_operation_end_to_end: stat('opencl_operation_end_to_end'),
                    opencl_host_to_device: stat('opencl_host_to_device'),
                    opencl_device_to_host: stat('opencl_device_to_host'),
                  }
                : null,
              gpu_configuration: r.gpu_device_name
                ? {
                    device_name: r.gpu_device_name,
                    driver_version: r.gpu_driver_version,
                    device_version: r.gpu_device_version,
                    global_memory_bytes: n('gpu_global_memory_bytes'),
                    maximum_allocation_bytes: n('gpu_max_allocation_bytes'),
                    local_memory_bytes: n('gpu_device_local_memory_bytes'),
                    device_max_work_group_size: n('gpu_device_max_work_group_size'),
                    tile_size: n('gpu_tile_size') ?? 0,
                    local_work_size: [n('gpu_local_work_rows'), n('gpu_local_work_cols')],
                    global_work_size: [n('gpu_global_work_rows'), n('gpu_global_work_cols')],
                    kernel_max_work_group_size: n('gpu_kernel_max_work_group_size'),
                    required_local_memory_bytes: n('gpu_required_local_memory_bytes'),
                    program_build_ms: n('gpu_program_build_ms'),
                    tuning_ms: n('tuning_ms'),
                    buffers_reused: bool('gpu_buffers_reused'),
                  }
                : null,
            },
          ],
        },
        source,
        phase,
      )
    } catch (e) {
      throw Error('Row ' + (index + 2) + ' · ' + String(e), { cause: e })
    }
  })
}
export function parse(data: string, filename: string, phase = 'local') {
  if (data.length > 4000000) throw Error('File exceeds 4 MB')
  if (/\.csv$/i.test(filename)) return fromCSV(data, filename, phase)
  if (!/\.json$/i.test(filename)) throw Error('Choose a CSV or JSON export')
  let raw: unknown
  try {
    raw = JSON.parse(data)
  } catch (cause) {
    throw Error('Invalid JSON. Choose an unmodified GPUForge report.', { cause })
  }
  return parseReport(raw, filename, phase)
}
export async function readUpload(file: File) {
  if (file.size > 4000000) throw Error('File exceeds 4 MB')
  return parse(await file.text(), file.name)
}
export function csv(records: Record<string, unknown>[]) {
  return Papa.unparse(records, { escapeFormulae: /^[\s\p{Cc}]*[=+@-]|^[\t\r]/u })
}
export function fmt(n?: number | null, d = 3) {
  return n == null || !Number.isFinite(n)
    ? '—'
    : n !== 0 && Math.abs(n) < 0.001
      ? n.toExponential(2)
      : n.toLocaleString('en-US', { maximumFractionDigits: d, minimumFractionDigits: d })
}
