import { useEffect, useState } from 'react'
import './App.css'

const WS_URL = import.meta.env.VITE_WS_URL || `ws://${window.location.hostname}:8000/ws`

const LEVEL_TEXT = {
  idle: 'WAITING',
  safe: 'NORMAL',
  warning: 'CAUTION',
  danger: 'ALARM',
}

function statusLevel(status) {
  if (!status) return 'idle'
  if (status.includes('DANGER')) return 'danger'
  if (status.includes('WARNING')) return 'warning'
  if (status.includes('SAFE')) return 'safe'
  return 'idle'
}

export default function App() {
  const [latest, setLatest] = useState(null)
  const [now, setNow] = useState(Date.now())

  useEffect(() => {
    const id = setInterval(() => setNow(Date.now()), 1000)
    return () => clearInterval(id)
  }, [])

  useEffect(() => {
    let ws = null
    let retryId = null
    let cancelled = false

    const connect = () => {
      if (cancelled) return
      ws = new WebSocket(WS_URL)

      ws.onclose = () => {
        if (!cancelled) retryId = setTimeout(connect, 2000)
      }
      ws.onerror = () => ws.close()
      ws.onmessage = (event) => {
        try {
          setLatest(JSON.parse(event.data))
        } catch (e) {
          console.warn('bad ws message', e)
        }
      }
    }

    connect()
    return () => {
      cancelled = true
      clearTimeout(retryId)
      ws?.close()
    }
  }, [])

  const level = statusLevel(latest?.status)

  return (
    <div className={`app level-${level}`}>
      <BackgroundLayer level={level} />
      <SideTicks />

      <div className="frame">
        <Header now={now} />
        <StatusBanner latest={latest} />
        <MetricsRow latest={latest} />
        <Footer level={level} />
      </div>
    </div>
  )
}

function BackgroundLayer({ level }) {
  return (
    <>
      <div className="bg-grid" />
      <div className={`bg-pulse pulse-${level}`} />
      <div className="bg-vignette" />
    </>
  )
}

function SideTicks() {
  const ticks = Array.from({ length: 32 })
  return (
    <>
      <div className="side-ticks left">
        {ticks.map((_, i) => (
          <span key={i} className={i % 5 === 0 ? 'major' : ''} />
        ))}
      </div>
      <div className="side-ticks right">
        {ticks.map((_, i) => (
          <span key={i} className={i % 5 === 0 ? 'major' : ''} />
        ))}
      </div>
    </>
  )
}

function Header({ now }) {
  const time = new Date(now)
  const hh = String(time.getHours()).padStart(2, '0')
  const mm = String(time.getMinutes()).padStart(2, '0')
  const ss = String(time.getSeconds()).padStart(2, '0')
  const date = time.toLocaleDateString( 'en-US', {day: '2-digit', month: 'short', year: 'numeric' })

  return (
    <header className="hdr">
      <div className="hdr-brand">
        <div className="hdr-id">EFWGDS-01</div>
        <div className="hdr-title">
          <span className="hdr-italic">Early Fire Warning and Gas Detection System</span>
        </div>
      </div>

      <div className="hdr-clock">
        <span className="t-num">{hh}</span>
        <span className="t-sep">:</span>
        <span className="t-num">{mm}</span>
        <span className="t-sep">:</span>
        <span className="t-num dim">{ss}</span>
        <span className="t-date">{date}</span>
      </div>
    </header>
  )
}

function StatusBanner({ latest }) {
  const label = latest?.status || 'NO DATA'
  return (
    <section className="banner">
      <div className="banner-tag">STATUS</div>
      <div className="banner-headline">
        <span className="banner-quote-l">“</span>
        <span className="banner-text">{label}</span>
        <span className="banner-quote-r">”</span>
      </div>
    </section>
  )
}

function MetricsRow({ latest }) {
  return (
    <section className="metrics">
      <MetricCard
        name="TEMPERATURE"
        value={latest?.temperature}
        format={(v) => v.toFixed(1)}
        unit="°C"
        zone={tempZone(latest?.temperature)}
      />
      <MetricCard
        name="HUMIDITY"
        value={latest?.humidity}
        format={(v) => v.toFixed(1)}
        unit="%"
        zone="neutral"
      />
      <MetricCard
        name="GAS"
        value={latest?.gas}
        format={(v) => Math.round(v).toString()}
        unit="ppm-r"
        zone={gasZone(latest?.gas)}
      />
    </section>
  )
}

function tempZone(t) {
  if (t == null) return 'neutral'
  if (t >= 35) return 'danger'
  if (t >= 30) return 'warn'
  return 'safe'
}
function gasZone(g) {
  if (g == null) return 'neutral'
  if (g >= 3000) return 'danger'
  if (g >= 2000) return 'warn'
  return 'safe'
}

function MetricCard({ name, value, unit, format, zone }) {
  const display = value == null ? '—' : format(value)
  return (
    <article className={`metric zone-${zone}`}>
      <div className="metric-head">
        <span className="metric-name">{name}</span>
        <span className="metric-zone">{zoneLabel(zone)}</span>
      </div>
      <div className="metric-readout">
        <span className="metric-val">{display}</span>
        <span className="metric-unit">{unit}</span>
      </div>
      <div className="metric-bar">
        <ZoneBar zone={zone} />
      </div>
    </article>
  )
}

function zoneLabel(z) {
  return { safe: 'NORMAL', warn: 'CAUTION', danger: 'CRITICAL', neutral: '—' }[z]
}

function ZoneBar({ zone }) {
  const segments = ['safe', 'warn', 'danger']
  return (
    <div className="zone-bar">
      {segments.map((s) => (
        <span key={s} className={`seg seg-${s} ${zone === s ? 'on' : ''}`} />
      ))}
    </div>
  )
}

function Footer({ level }) {
  return (
    <footer className="ftr">
      <span className="ftr-mid">— {LEVEL_TEXT[level]} —</span>
    </footer>
  )
}
