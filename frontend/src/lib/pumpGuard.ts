/**
 * Pump dry-run guard times, per tank (tanks/{id}/pumpGuard, Admin Panel -> Tank N -> Pump Dry-Run Guard).
 *
 * While the pump runs, the controller stops it when the level has not risen minRisePercent
 * within noRiseMinutes, or when one run reaches maxRunMinutes. It then sets tanks/{id}/pumpFault
 * and blocks automatic starts until the pump is turned ON from the Dashboard.
 *
 * Missing or invalid = DEFAULT_PUMP_GUARD, the values built into the firmware. The four
 * sketches repeat these limits in the command poll ("DRY-RUN GUARD TIMES"); change both together.
 * The database rules (tanks/$tankId/pumpGuard) check the same limits.
 */

export interface PumpGuard {
  /** The level must rise minRisePercent within this many minutes (whole minutes) */
  noRiseMinutes: number;
  /** Rise in level % that counts as "rising" (whole %, above the 2 % level deadband) */
  minRisePercent: number;
  /** Longest single pump run in minutes (whole minutes) */
  maxRunMinutes: number;
}

/** The firmware defaults (PUMP_NO_RISE_TIMEOUT_MS, PUMP_MIN_RISE_PERCENT, PUMP_MAX_RUN_MS) */
export const DEFAULT_PUMP_GUARD: PumpGuard = { noRiseMinutes: 10, minRisePercent: 3, maxRunMinutes: 60 };

export const PUMP_GUARD_LIMITS = {
  noRiseMinutes: { min: 2, max: 240 },
  minRisePercent: { min: 3, max: 20 },
  maxRunMinutes: { min: 5, max: 1440 },
} as const;

const LABELS: Record<keyof PumpGuard, string> = {
  minRisePercent: 'Required rise',
  noRiseMinutes: 'Rise time',
  maxRunMinutes: 'Maximum run time',
};

const UNITS: Record<keyof PumpGuard, string> = {
  minRisePercent: '%',
  noRiseMinutes: ' min',
  maxRunMinutes: ' min',
};

/** Every reason the values cannot be used (empty = valid). */
export function pumpGuardProblems(g: PumpGuard): string[] {
  const problems: string[] = [];
  for (const key of ['minRisePercent', 'noRiseMinutes', 'maxRunMinutes'] as const) {
    const v = g[key];
    const { min, max } = PUMP_GUARD_LIMITS[key];
    if (typeof v !== 'number' || !Number.isFinite(v)) {
      problems.push(`${LABELS[key]} must be a number`);
    } else if (!Number.isInteger(v)) {
      problems.push(`${LABELS[key]} must be a whole number`);
    } else if (v < min || v > max) {
      problems.push(`${LABELS[key]} must be from ${min}${UNITS[key]} to ${max}${UNITS[key]}`);
    }
  }
  if (problems.length === 0 && g.maxRunMinutes <= g.noRiseMinutes) {
    problems.push('Maximum run time must be longer than the rise time');
  }
  return problems;
}

/** A tank's saved pumpGuard when it is complete and valid, else null (the defaults apply). */
export function parsePumpGuard(raw: unknown): PumpGuard | null {
  if (!raw || typeof raw !== 'object') return null;
  const r = raw as Record<string, unknown>;
  const n = (v: unknown) => (typeof v === 'number' ? v : NaN);
  const g: PumpGuard = {
    noRiseMinutes: n(r.noRiseMinutes),
    minRisePercent: n(r.minRisePercent),
    maxRunMinutes: n(r.maxRunMinutes),
  };
  return pumpGuardProblems(g).length === 0 ? g : null;
}

/** The guard a tank's controller uses: its own when set and valid, else the defaults. */
export const effectivePumpGuard = (tank?: { pumpGuard?: PumpGuard | null } | null): PumpGuard =>
  parsePumpGuard(tank?.pumpGuard) ?? DEFAULT_PUMP_GUARD;

export const isDefaultPumpGuard = (g: PumpGuard): boolean =>
  g.noRiseMinutes === DEFAULT_PUMP_GUARD.noRiseMinutes &&
  g.minRisePercent === DEFAULT_PUMP_GUARD.minRisePercent &&
  g.maxRunMinutes === DEFAULT_PUMP_GUARD.maxRunMinutes;

/** "3% rise in 10 min, max run 60 min" (audit log and the save summary) */
export const describePumpGuard = (g: PumpGuard): string =>
  `${g.minRisePercent}% rise in ${g.noRiseMinutes} min, max run ${g.maxRunMinutes} min`;
