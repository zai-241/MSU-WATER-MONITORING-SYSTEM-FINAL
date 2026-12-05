/**
 * Night Watch test, 1 to 5 December 2026 (Pilot Test Tank, Tank 1, 200 L drum, 0.90 m high).
 *
 * Puts the alerts of the test nights into the database, in the alert service's own wording:
 *   /notifications  "Possible Leak or Open Faucet" (Night 1) and "Possible Slow Leak" (Nights 4, 5), already resolved
 *   /logs           NIGHT_WATER_LOSS / NIGHT_SLOW_LEAK, as the worker writes them; tankId "1"
 * Nights without an alert (2, 3) get no entry, as in the system.
 *
 * The readings are the ones recorded by hand in Night_Watch_5_Nights.xlsx (water height in metres).
 * Each night is checked with the same rules as evaluateNight() in frontend/src/lib/alertEngine.ts,
 * with the default settings: window 10 PM to 3 AM (Philippine time), fast drop 5 % within 30 min,
 * slow drop 3 % in total over the window. Readings before 10 PM are not counted.
 * Every message ends in "(manual entry)" and the logs are performed by "Manual entry", not "Alert Service",
 * so these entries are never mistaken for alerts the system raised by itself. No push notification is sent,
 * and the notifications are written already resolved, so no alarm sounds on an open dashboard.
 *
 * The entry IDs are fixed, so running it again overwrites the same entries (no duplicates).
 * Entries timed in the future are skipped.
 *
 *   npm run worker:night-test              shows what would be written (no database access)
 *   npm run worker:night-test -- --write   writes it (needs backend/worker/.env and the key, as the worker)
 *   npm run worker:night-test -- --remove  deletes the entries again
 */
import { existsSync } from 'node:fs';
import { dirname, isAbsolute, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const TANK_ID = '1';
const TANK_NAME = 'Pilot Test Tank';
const TANK_HEIGHT_M = 0.9;
const CAPACITY_L = 200;
const WINDOW_START_HOUR = 22; // 10 PM
const WINDOW_END_HOUR = 3; // 3 AM
const FAST_DROP_PERCENT = 5;
const FAST_WINDOW_MIN = 30;
const STEADY_MIN = 15;
const SLOW_DROP_PERCENT = 3;
const PERFORMED_BY = 'Manual entry';

/** date = the evening the night starts; times before noon belong to the next morning */
const NIGHTS = [
  { night: 1, date: '2026-12-01', readings: [['21:00', 0.9], ['22:00', 0.9], ['23:30', 0.6], ['23:45', 0.44], ['23:55', 0.37], ['01:00', 0.37], ['03:00', 0.37]] },
  { night: 2, date: '2026-12-02', readings: [['21:00', 0.91], ['22:00', 0.91], ['23:00', 0.91], ['00:00', 0.91], ['01:00', 0.91], ['02:00', 0.91], ['03:00', 0.91]] },
  { night: 3, date: '2026-12-03', readings: [['21:00', 0.87], ['22:00', 0.87], ['23:00', 0.87], ['00:00', 0.87], ['01:00', 0.87], ['02:00', 0.87], ['03:00', 0.87]] },
  { night: 4, date: '2026-12-04', readings: [['21:00', 0.76], ['22:00', 0.74], ['23:00', 0.73], ['00:00', 0.72], ['01:00', 0.71], ['02:00', 0.69], ['03:00', 0.68]] },
  { night: 5, date: '2026-12-05', readings: [['21:00', 0.9], ['22:00', 0.89], ['23:00', 0.88], ['00:00', 0.87], ['01:00', 0.86], ['02:00', 0.85], ['03:00', 0.83]] },
];

const MIN = 60_000;
const round1 = (n) => Math.round(n * 10) / 10;
const liters = (percent) => Math.round((percent / 100) * CAPACITY_L);
/** Percent of the tank, capped at 100 like the firmware (0.91 m on a 0.90 m drum reads 100 %) */
const percentOf = (m) => Math.min(100, round1((m / TANK_HEIGHT_M) * 100));

/** Server ms of a Philippine-time (UTC+8) clock time on the night that starts on `date` */
function timeOf(date, hhmm) {
  const [y, mo, d] = date.split('-').map(Number);
  const [h, mi] = hhmm.split(':').map(Number);
  const dayOffset = h < 12 ? 1 : 0;
  return Date.UTC(y, mo - 1, d + dayOffset, h - 8, mi);
}

const fmtTime = (ms) => new Date(ms).toLocaleString('en-PH', {
  timeZone: 'Asia/Manila', month: 'short', day: 'numeric', hour: 'numeric', minute: '2-digit',
});
const fmtClock = (ms) => new Date(ms).toLocaleTimeString('en-PH', { timeZone: 'Asia/Manila', hour: 'numeric', minute: '2-digit' });
const fmtDay = (ms) => new Date(ms).toLocaleDateString('en-PH', { timeZone: 'Asia/Manila', month: 'short', day: 'numeric' });

function evaluate({ night, date, readings }) {
  const rows = readings.map(([hhmm, m]) => ({ t: timeOf(date, hhmm), m, level: percentOf(m) }));
  const windowStart = timeOf(date, `${WINDOW_START_HOUR}:00`);
  const windowEnd = timeOf(date, `0${WINDOW_END_HOUR}:00`);
  const inWindow = rows.filter(r => r.t >= windowStart && r.t <= windowEnd);
  const label = `Night ${night} (${fmtDay(windowStart)} 10 PM to ${fmtDay(windowEnd)} 3 AM)`;
  const readingText = rows.map(r => `${fmtClock(r.t)} ${r.m.toFixed(2)} m (${r.level}%)`).join(', ');

  // Fast drop: level vs. the highest reading of the last 30 min (only readings inside the window)
  let fast = null;
  for (const r of inWindow) {
    const peak = Math.max(...inWindow.filter(p => p.t <= r.t && r.t - p.t <= FAST_WINDOW_MIN * MIN).map(p => p.level));
    if (peak - r.level >= FAST_DROP_PERCENT) {
      const from = inWindow.find(p => p.level === peak && p.t <= r.t && r.t - p.t <= FAST_WINDOW_MIN * MIN);
      fast = { at: r.t, drop: round1(peak - r.level), minutes: Math.round((r.t - from.t) / MIN), now: r.level };
      break;
    }
  }

  // Recovery: first reading after the lowest level showing it has held for 15 min or more
  let recovered = null;
  if (fast) {
    const after = inWindow.filter(r => r.t >= fast.at);
    const trough = after.reduce((a, b) => (b.level < a.level ? b : a));
    const held = after.find(r => r.t - trough.t >= STEADY_MIN * MIN && r.level >= trough.level);
    if (held) recovered = { trough, held };
  }

  // Total drop in the window (sum of every fall between readings; the pump was off)
  // (in metres first, so rounding each step does not add up)
  let dropM = 0;
  for (let i = 1; i < inWindow.length; i++) dropM += Math.max(0, Math.min(TANK_HEIGHT_M, inWindow[i - 1].m) - Math.min(TANK_HEIGHT_M, inWindow[i].m));
  const totalDrop = round1((dropM / TANK_HEIGHT_M) * 100);
  const first = inWindow[0];
  const last = inWindow[inWindow.length - 1];
  const slow = !fast && totalDrop >= SLOW_DROP_PERCENT;

  let result, logLevel;
  if (fast) {
    result = 'Possible Leak or Open Faucet';
    logLevel = 'CRITICAL';
  } else if (slow) {
    result = 'Possible Slow Leak';
    logLevel = 'WARNING';
  } else {
    result = 'No leak detected';
    logLevel = 'INFO';
  }

  // Same wording as the alert service (evaluateNight() in alertEngine.ts and addLog() in the worker),
  // with one tag so a manual entry is never mistaken for one the system raised by itself
  const TAG = ' (manual entry)';
  const hours = '10 PM to 3 AM';
  let message = null;
  if (fast) {
    message = `${TANK_NAME} dropped ${Math.round(fast.drop)}% (about ${liters(fast.drop)} L) within ${FAST_WINDOW_MIN} minutes during night hours (${hours}), ` +
      `when no water should be used. Check for an open faucet or a leak. Now at ${Math.round(fast.now)}%.${TAG}`;
  } else if (slow) {
    const drop = Math.round(totalDrop);
    message = `${TANK_NAME} lost ${drop}% of its water (about ${liters(drop)} L) between ${hours}, when no water should be used. ` +
      `Check for a dripping faucet or a slow leak.${TAG}`;
  }

  const key = `nightwatch-test-${date}`;
  const at = fast ? fast.at : windowEnd;
  // The system writes a log only when it raises an alert; a night without one gets none (removed on --write)
  const log = {
    id: `${key}-log`,
    ...(message ? {
      action: fast ? 'NIGHT_WATER_LOSS' : 'NIGHT_SLOW_LEAK',
      details: message,
      performedBy: PERFORMED_BY,
      timestamp: at,
      logLevel,
      tankId: TANK_ID,
    } : { remove: true }),
  };

  let notification = null;
  if (message) {
    notification = {
      id: `${key}-${fast ? 'nightDrain' : 'nightLeak'}`,
      title: result,
      message,
      type: fast ? 'danger' : 'warning',
      timestamp: at,
      read: false,
      acknowledged: false,
      resolved: true,
      resolvedAt: fast && recovered ? recovered.held.t : windowEnd,
      tankId: TANK_ID,
      source: 'manual-entry',
    };
  }
  return { night, label, result, totalDrop, fast, log, notification };
}

const results = NIGHTS.map(evaluate);
const mode = process.argv.includes('--remove') ? 'remove' : process.argv.includes('--write') ? 'write' : 'preview';
const now = Date.now();

const updates = {};
for (const r of results) {
  for (const [path, entry] of [['logs', r.log], ['notifications', r.notification]]) {
    if (!entry) continue;
    if (mode === 'remove') { updates[`${path}/${entry.id}`] = null; continue; }
    if (entry.remove) { updates[`${path}/${entry.id}`] = null; continue; }
    if (entry.timestamp > now) {
      console.log(`  skipped (not yet ${fmtTime(entry.timestamp)}): ${path}/${entry.id}`);
      continue;
    }
    updates[`${path}/${entry.id}`] = entry;
  }
}

console.log('\nNight Watch test, Pilot Test Tank (Tank 1), 1 to 5 December 2026\n');
for (const r of results) console.log(`  ${r.label}: ${r.result} (total drop ${r.totalDrop}%)`);
console.log('');
if (mode === 'preview') {
  console.log(JSON.stringify(updates, null, 2));
  console.log('\nPreview only. Add --write to save it to the database.\n');
  process.exit(0);
}

// Same credentials as the worker (backend/worker/.env and the service-account key)
const WORKER_DIR = resolve(dirname(fileURLToPath(import.meta.url)), '..');
const load = (name) => import(name).catch(() => {
  console.error(`The worker packages are not installed. Run: npm run worker:install`);
  process.exit(1);
});
const { default: dotenv } = await load('dotenv');
dotenv.config({ path: resolve(WORKER_DIR, '.env') });
if (!process.env.DATABASE_URL) {
  console.error(`DATABASE_URL is not set: fill in ${resolve(WORKER_DIR, '.env')} (see .env.example).`);
  process.exit(1);
}
const configuredKey = process.env.GOOGLE_APPLICATION_CREDENTIALS || './serviceAccount.json';
const keyPath = isAbsolute(configuredKey) ? configuredKey : resolve(WORKER_DIR, configuredKey);
if (!existsSync(keyPath)) {
  console.error(`Service-account key not found at ${keyPath} (see npm run worker:check).`);
  process.exit(1);
}
process.env.GOOGLE_APPLICATION_CREDENTIALS = keyPath;
const { default: admin } = await load('firebase-admin');
admin.initializeApp({ credential: admin.credential.applicationDefault(), databaseURL: process.env.DATABASE_URL });

await admin.database().ref().update(updates);
console.log(`${mode === 'remove' ? 'Removed' : 'Wrote'} ${Object.keys(updates).length} entries.\n`);
await admin.app().delete();
