import { createRoot } from 'react-dom/client'
import { Suspense, lazy, useState, useEffect, useRef, type ComponentType } from 'react'
import { MotionConfig, motion, AnimatePresence } from 'motion/react'
import { Dialog } from 'radix-ui'
import { Command } from 'cmdk'
import {
  LayoutDashboard,
  ChartNoAxesCombined,
  Layers3,
  Grid2X2,
  Boxes,
  Cpu,
  Workflow,
  BookOpen,
  Download,
  PanelLeft,
  Menu,
  Search,
  X,
  Upload,
  Database,
  ChevronRight,
  ArrowUpRight,
  FileUp,
  Check,
  ChevronDown,
} from 'lucide-react'
import { Button } from './Button'
import { Context, go, repo, links, download } from './shared'
import { jobs, phaseLabels, readUpload, type Row } from './data'
import Overview from './Overview'
import './style.css'

const Guide = lazy(() => import('./Guide'))
const pages: Record<string, [string, typeof Cpu, ComponentType]> = {
  overview: ['Overview', LayoutDashboard, Overview],
  benchmarks: ['Benchmark Explorer', ChartNoAxesCombined, lazy(() => import('./Explorer'))],
  workloads: ['Workload Explorer', Layers3, lazy(() => import('./Workloads'))],
  kernels: ['Kernel Analysis', Grid2X2, lazy(() => import('./Kernels'))],
  lab: ['Simulation Lab', Boxes, lazy(() => import('./Lab'))],
  hardware: ['Hardware', Cpu, Guide],
  architecture: ['Architecture', Workflow, lazy(() => import('./Architecture'))],
  docs: ['Documentation', BookOpen, Guide],
  downloads: ['Downloads', Download, Guide],
}
export const titles = Object.keys(pages)
function route() {
  const [slug, params] = location.hash.slice(2).split('?')
  return {
    page: titles.includes(slug) ? slug : 'overview',
    query: Object.fromEntries(new URLSearchParams(params)),
  }
}
export function App({ rows }: { rows: Row[] }) {
  const [{ page, query }, setRoute] = useState(route)
  const [small, collapse] = useState(() => localStorage.getItem('compact') === '1')
  const [modal, show] = useState('')
  const [error, setError] = useState('')
  const [uploads, setUploads] = useState<Record<string, Row[]>>({})
  const counter = useRef(0)
  const [title, , Page] = pages[page]
  const phase =
    page === 'benchmarks' && Object.hasOwn({ ...phaseLabels, ...uploads }, query.dataset)
      ? query.dataset
      : page === 'kernels'
        ? '5'
        : '6'
  const datasets = {
    ...phaseLabels,
    ...Object.fromEntries(Object.entries(uploads).map(([k, v]) => [k, v[0].source])),
  }
  function select(dataset: string) {
    show('')
    go('benchmarks', { dataset })
  }
  async function upload(file?: File) {
    if (!file) return
    setError('')
    try {
      const id = 'local-' + ++counter.current,
        list = await readUpload(file)
      setUploads((prev) => ({ ...prev, [id]: list.map((r) => ({ ...r, phase: id })) }))
      select(id)
    } catch (e) {
      setError(e instanceof Error ? e.message : 'Could not read report')
    }
  }
  useEffect(() => {
    function nav() {
      setRoute(route())
      show('')
      window.scrollTo(0, 0)
    }
    function key(e: KeyboardEvent) {
      if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') {
        e.preventDefault()
        show((v) => (v === 'command' ? '' : 'command'))
      }
    }
    addEventListener('hashchange', nav)
    addEventListener('keydown', key)
    return () => {
      removeEventListener('hashchange', nav)
      removeEventListener('keydown', key)
    }
  }, [])
  useEffect(() => {
    document.title = title + ' · GPUForge'
  }, [title])
  const nav = (
    <>
      <div className="brand">
        <img src="/forge.svg" width="28" alt="" />
        <b>GPUForge</b>
      </div>
      <nav>
        {Object.entries(pages).map(([id, [label, Icon]], index) => (
          <div key={id}>
            {[0, 4, 7].includes(index) && (
              <div className="eyebrow">
                {index === 0 ? 'Workspace' : index === 4 ? 'System' : 'Resources'}
              </div>
            )}
            <a
              title={label}
              aria-current={page === id ? 'page' : undefined}
              href={id === 'benchmarks' ? '#/benchmarks?job=matmul' : '#/' + id}
              onClick={() => show('')}
            >
              <Icon />
              <span>{label}</span>
            </a>
          </div>
        ))}
        <a href={repo} target="_blank" rel="noreferrer" title="GitHub repository">
          <svg viewBox="0 0 24 24" fill="currentColor">
            <path d="M12 1a11 11 0 0 0-3.5 21.4c.5.1.7-.2.7-.5v-2c-3 .7-3.7-1.3-3.7-1.3-.5-1.3-1.2-1.6-1.2-1.6-1-.7.1-.7.1-.7 1.1.1 1.7 1.2 1.7 1.2 1 1.7 2.6 1.2 3.2.9.1-.7.4-1.2.7-1.5-2.5-.3-5-1.2-5-5.5 0-1.2.4-2.2 1.1-3-.1-.3-.5-1.4.1-3 0 0 .9-.3 3 1.1a11 11 0 0 1 5.6 0c2.1-1.4 3-1.1 3-1.1.6 1.6.2 2.7.1 3 .7.8 1.1 1.8 1.1 3 0 4.3-2.6 5.2-5 5.5.4.3.8 1 .8 2v3c0 .3.2.6.7.5A11 11 0 0 0 12 1" />
          </svg>
          <span>GitHub repository</span>
          <ArrowUpRight className="ml-auto" />
        </a>
      </nav>
      <div className="sidefoot">
        <span className="dot" />
        <span>
          Native results
          <small>
            {new Set(rows.map((r) => r.source)).size} reports · {rows.length} records
          </small>
        </span>
      </div>
    </>
  )
  function action(label: string, fn: () => void) {
    return (
      <Command.Item
        key={label}
        onSelect={() => {
          show('')
          fn()
        }}
      >
        {label}
      </Command.Item>
    )
  }
  const openUpload = () => {
    setError('')
    show('import')
  }
  return (
    <MotionConfig reducedMotion="user" transition={{ duration: 0.18, ease: [0.23, 1, 0.32, 1] }}>
      <Context.Provider
        value={{
          rows,
          query: { ...query, page },
          uploads,
          upload: openUpload,
          remove: (id) => {
            setUploads((prev) => Object.fromEntries(Object.entries(prev).filter(([k]) => k !== id)))
            if (id === phase) select('6')
            else if (query.compare === id) go('benchmarks', { ...query, compare: '' })
          },
        }}
      >
        <div className={'shell ' + (small ? 'compact' : '')}>
          <a
            href="#content"
            className="skip"
            onClick={(e) => {
              e.preventDefault()
              document.getElementById('content')?.focus()
            }}
          >
            Skip to content
          </a>
          <motion.aside layout="position" style={{ width: small ? 62 : 222 }}>
            {nav}
          </motion.aside>
          <motion.div layout="position" className="workspace">
            <header>
              <Button
                size="icon"
                variant="ghost"
                aria-label="Toggle sidebar"
                className="desktop"
                onClick={() => {
                  collapse(!small)
                  localStorage.setItem('compact', small ? '0' : '1')
                }}
              >
                <PanelLeft />
              </Button>
              <Button
                size="icon"
                variant="ghost"
                className="mobile"
                aria-label="Open navigation"
                onClick={() => show('nav')}
              >
                <Menu />
              </Button>
              <a className="crumb" href="#/overview">
                Workspace
              </a>
              <ChevronRight className="crumb" size={13} />
              <strong>{title}</strong>
              <Button
                variant="ghost"
                className="search ml-auto"
                aria-label="Search commands"
                onClick={() => show('command')}
              >
                <Search />
                <span>Search</span>
                <kbd>Ctrl K</kbd>
              </Button>
              <Button
                aria-label="Select dataset"
                className="dataset"
                onClick={() => show('datasets')}
              >
                <Database />
                <span>{datasets[phase] ?? 'Data'}</span>
                <ChevronDown />
              </Button>
              <Button size="icon" title="Import file" aria-label="Import file" onClick={openUpload}>
                <Upload />
              </Button>
            </header>
            <main id="content" tabIndex={-1}>
              <Suspense fallback={<p role="status">Loading workspace…</p>}>
                <Page />
              </Suspense>
            </main>
          </motion.div>
        </div>
        <Dialog.Root open={!!modal} onOpenChange={(v) => !v && show('')}>
          <AnimatePresence>
            {modal && (
              <Dialog.Portal forceMount>
                <Dialog.Overlay className="overlay" />
                <Dialog.Content aria-describedby={undefined} asChild>
                  <motion.div
                    key={modal}
                    className={'modal ' + modal}
                    initial={modal === 'command' ? false : { opacity: 0, y: -8 }}
                    animate={{ opacity: 1, y: 0 }}
                    exit={modal === 'command' ? {} : { opacity: 0, y: -6 }}
                  >
                    <Dialog.Title className={['nav', 'command'].includes(modal) ? 'sr-only' : ''}>
                      {
                        (
                          {
                            nav: 'Navigation',
                            command: 'Command palette',
                            import: 'Import benchmark',
                            datasets: 'Explore a dataset',
                          } as Record<string, string>
                        )[modal]
                      }
                    </Dialog.Title>
                    <Dialog.Close className="close" aria-label="Close">
                      <X />
                    </Dialog.Close>
                    {modal === 'nav' ? (
                      nav
                    ) : modal === 'command' ? (
                      <Command label="Command palette">
                        <Command.Input autoFocus placeholder="Search pages, workloads, actions…" />
                        <Command.List>
                          <Command.Empty>No results</Command.Empty>
                          <Command.Group heading="Navigate">
                            {Object.entries(pages).map(([k, [l]]) => action(l, () => go(k)))}
                          </Command.Group>
                          <Command.Group heading="Actions">
                            {action('Import benchmark', openUpload)}
                            {action('Reset filters', () => select(phase))}
                            {['csv', 'json'].map((f) =>
                              action('Export ' + f.toUpperCase(), () => {
                                if (page === 'benchmarks')
                                  window.dispatchEvent(
                                    new CustomEvent('forge-export', { detail: f }),
                                  )
                                else
                                  download(
                                    rows.filter((r) => r.phase === phase),
                                    f === 'csv' ? 'csv' : 'json',
                                  )
                              }),
                            )}
                          </Command.Group>
                          <Command.Group heading="Datasets">
                            {Object.entries(datasets).map(([k, l]) => action(l, () => select(k)))}
                          </Command.Group>
                          <Command.Group heading="Workloads">
                            {links.map((k) => action(jobs[k], () => go('workloads', { job: k })))}
                          </Command.Group>
                        </Command.List>
                      </Command>
                    ) : modal === 'datasets' ? (
                      <>
                        <p>Open a report collection in Benchmark Explorer.</p>
                        {Object.entries(datasets)
                          .reverse()
                          .map(([k, l]) => (
                            <div className="line" key={k}>
                              <button onClick={() => select(k)}>
                                {l}
                                {phase === k && <Check size={15} />}
                              </button>
                              {uploads[k] && (
                                <button
                                  onClick={() => {
                                    setUploads((prev) =>
                                      Object.fromEntries(
                                        Object.entries(prev).filter(([key]) => key !== k),
                                      ),
                                    )
                                    if (phase === k || query.compare === k) select('6')
                                  }}
                                >
                                  Remove
                                </button>
                              )}
                            </div>
                          ))}
                        <Button onClick={openUpload}>
                          <FileUp />
                          Import local file
                        </Button>
                      </>
                    ) : (
                      <>
                        <label
                          className="drop"
                          onDragOver={(e) => e.preventDefault()}
                          onDrop={(e) => {
                            e.preventDefault()
                            void upload(e.dataTransfer.files[0])
                          }}
                        >
                          <FileUp />
                          <b>Drop a native CSV or JSON report here</b>
                          <input
                            type="file"
                            accept=".csv,.json"
                            onChange={(e) => {
                              void upload(e.target.files?.[0])
                              e.target.value = ''
                            }}
                          />
                        </label>
                        <p>
                          Versions 1–4 · 4 MB maximum · 2,500 records. Files stay in memory on this
                          device until removed or refreshed.
                        </p>
                        {error && (
                          <div className="error" role="alert">
                            {error}
                          </div>
                        )}
                      </>
                    )}
                  </motion.div>
                </Dialog.Content>
              </Dialog.Portal>
            )}
          </AnimatePresence>
        </Dialog.Root>
      </Context.Provider>
    </MotionConfig>
  )
}
const container = document.getElementById('root')
if (container) {
  const root = createRoot(container)
  root.render(
    <p className="loading" role="status">
      Loading native benchmark reports…
    </p>,
  )
  fetch('/manifest.json')
    .then((r) => {
      if (!r.ok) throw Error()
      return r.json()
    })
    .then((data: { rows: Row[] }[]) => root.render(<App rows={data.flatMap((d) => d.rows)} />))
    .catch(() =>
      root.render(
        <p className="loading" role="alert">
          Could not load the benchmark manifest.{' '}
          <button onClick={() => location.reload()}>Retry</button>
        </p>,
      ),
    )
}
