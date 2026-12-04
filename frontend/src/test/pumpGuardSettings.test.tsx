/**
 * Pump dry-run guard times per tank (tanks/{id}/pumpGuard): the shared checks in lib/pumpGuard.ts,
 * the Admin Panel form (Tank N -> Pump Dry-Run Guard), the database rules and the four sketches.
 */
import { describe, it, expect, vi, beforeEach } from 'vitest';
import { render, screen, fireEvent, waitFor, within } from '@testing-library/react';
import fs from 'node:fs';
import path from 'node:path';
import type { Tank, SystemConfig } from '@/store/useStore';
import {
  DEFAULT_PUMP_GUARD,
  describePumpGuard,
  effectivePumpGuard,
  parsePumpGuard,
  pumpGuardProblems,
} from '@/lib/pumpGuard';

describe('lib/pumpGuard', () => {
  it('accepts the defaults and sensible own times', () => {
    expect(pumpGuardProblems(DEFAULT_PUMP_GUARD)).toEqual([]);
    expect(pumpGuardProblems({ noRiseMinutes: 45, minRisePercent: 3, maxRunMinutes: 900 })).toEqual([]);
  });

  it('rejects values outside the limits, fractions and a maximum not above the rise time', () => {
    expect(pumpGuardProblems({ ...DEFAULT_PUMP_GUARD, minRisePercent: 2 })[0]).toMatch(/Required rise must be from 3%/);
    expect(pumpGuardProblems({ ...DEFAULT_PUMP_GUARD, noRiseMinutes: 1 })[0]).toMatch(/Rise time must be from 2 min/);
    expect(pumpGuardProblems({ ...DEFAULT_PUMP_GUARD, maxRunMinutes: 2000 })[0]).toMatch(/Maximum run time must be from 5 min to 1440 min/);
    expect(pumpGuardProblems({ ...DEFAULT_PUMP_GUARD, noRiseMinutes: 7.5 })[0]).toMatch(/whole number/);
    expect(pumpGuardProblems({ ...DEFAULT_PUMP_GUARD, noRiseMinutes: NaN })[0]).toMatch(/must be a number/);
    expect(pumpGuardProblems({ noRiseMinutes: 30, minRisePercent: 3, maxRunMinutes: 30 })[0]).toMatch(/longer than the rise time/);
  });

  it('parses only a complete, valid record; anything else means the defaults', () => {
    expect(parsePumpGuard({ noRiseMinutes: 20, minRisePercent: 4, maxRunMinutes: 120 })).toEqual({ noRiseMinutes: 20, minRisePercent: 4, maxRunMinutes: 120 });
    expect(parsePumpGuard({ noRiseMinutes: 20, minRisePercent: 4 })).toBeNull();
    expect(parsePumpGuard({ noRiseMinutes: '20', minRisePercent: 4, maxRunMinutes: 120 })).toBeNull();
    expect(parsePumpGuard(null)).toBeNull();
    expect(effectivePumpGuard({ pumpGuard: null })).toEqual(DEFAULT_PUMP_GUARD);
    expect(describePumpGuard(DEFAULT_PUMP_GUARD)).toBe('3% rise in 10 min, max run 60 min');
  });
});

// --- Admin Panel form -----------------------------------------------------------

const makeTank = (id: string, extra: Partial<Tank> = {}): Tank => ({
  id,
  name: `Reservoir Tank ${id}`,
  waterLevel: 50,
  phLevel: 7,
  waterHeight: 0.45,
  status: 'safe',
  assignedWorker: null,
  pumpOn: false,
  enabled: true,
  levelVmin: 0.6,
  levelVmax: 1.36,
  tankHeight: 0.9,
  capacityLiters: 200,
  levelOffset: 0,
  phNeutralVoltage: 2.5,
  phSlope: 0.18,
  phOffset: 0,
  phSensorOk: true,
  levelSensorOk: true,
  ...extra,
});

let mockTanks: Tank[] = [];
let mockRole = 'admin';

const mockConfig: SystemConfig = {
  lowLevelThreshold: 15,
  overflowThreshold: 95,
  minPh: 6.5,
  maxPh: 8.5,
  maintenanceMode: false,
  pumpControlLock: false,
  offlineThresholdSec: 30,
  repeatIntervalSec: 60,
  soundEnabled: true,
  pushEnabled: true,
};

const mockUpdateTank = vi.fn().mockResolvedValue(undefined);
const mockUpdateConfig = vi.fn().mockResolvedValue(undefined);
const mockAddSystemLog = vi.fn();

vi.mock('@/store/useStore', async (importOriginal) => {
  const actual = await importOriginal<typeof import('@/store/useStore')>();
  return {
    ...actual,
    useTanks: () => ({ tanks: mockTanks, updateTank: mockUpdateTank, serverTimeOffset: 0 }),
    useConfig: () => ({ config: mockConfig, updateConfig: mockUpdateConfig }),
    useWorkerStatus: () => ({ active: true, lastSeen: Date.now() }),
    useServerTimeOffset: () => 0,
    addSystemLog: (...args: unknown[]) => mockAddSystemLog(...args),
  };
});

vi.mock('@/hooks/useAuth', () => ({
  useAuth: () => ({ currentUser: { id: 'u1', username: 'admin', role: mockRole } }),
}));

vi.mock('@/pages/admin/DeviceAccounts', () => ({ default: () => null }));
vi.mock('@/config/firebase', () => ({ database: {}, firestore: {}, auth: {} }));

import Configuration from '@/pages/admin/Configuration';

const section = () => screen.getByTestId('pump-guard-settings');
const riseInput = () => within(section()).getByLabelText('Required Rise (%)') as HTMLInputElement;
const timeInput = () => within(section()).getByLabelText('Rise Time (min)') as HTMLInputElement;
const maxInput = () => within(section()).getByLabelText('Maximum Run Time (min)') as HTMLInputElement;

const save = () => {
  fireEvent.click(screen.getByRole('button', { name: /Save All Configurations/ }));
  fireEvent.click(screen.getByRole('button', { name: 'Confirm & Apply' }));
};

const calibrationLogDetails = () =>
  mockAddSystemLog.mock.calls
    .map(([entry]) => entry as { action: string; details: string })
    .find(entry => entry.action === 'Calibration Updated')?.details;

describe('Admin Panel: pump dry-run guard', () => {
  beforeEach(() => {
    vi.clearAllMocks();
    mockRole = 'admin';
    mockTanks = [makeTank('1', { lastUpdate: Date.now() }), makeTank('2'), makeTank('3'), makeTank('4')];
  });

  it('shows the defaults for a tank without its own times and saves them as none', async () => {
    render(<Configuration />);
    expect(riseInput().value).toBe('3');
    expect(timeInput().value).toBe('10');
    expect(maxInput().value).toBe('60');
    expect(section()).toHaveTextContent('Using the defaults: 3% rise in 10 min, max run 60 min');

    save();
    await waitFor(() => expect(mockUpdateTank).toHaveBeenCalledTimes(1));
    expect(mockUpdateTank.mock.calls[0][1].pumpGuard).toBeNull();
    expect(calibrationLogDetails() ?? '').not.toContain('Pump dry-run guard');
  });

  it('saves a tank its own times and logs the change', async () => {
    render(<Configuration />);
    fireEvent.change(timeInput(), { target: { value: '45' } });
    fireEvent.change(maxInput(), { target: { value: '900' } });
    expect(section()).toHaveTextContent("This tank's own times: 3% rise in 45 min, max run 900 min");

    save();
    await waitFor(() => expect(mockUpdateTank).toHaveBeenCalledTimes(1));
    const [id, updates] = mockUpdateTank.mock.calls[0];
    expect(id).toBe('1');
    expect(updates.pumpGuard).toEqual({ noRiseMinutes: 45, minRisePercent: 3, maxRunMinutes: 900 });
    expect(calibrationLogDetails()).toContain('Pump dry-run guard (3% rise in 10 min, max run 60 min -> 3% rise in 45 min, max run 900 min)');
  });

  it('loads saved own times and goes back to the defaults', async () => {
    mockTanks[0] = makeTank('1', { pumpGuard: { noRiseMinutes: 20, minRisePercent: 4, maxRunMinutes: 120 } });
    render(<Configuration />);
    expect(timeInput().value).toBe('20');
    expect(riseInput().value).toBe('4');
    fireEvent.click(within(section()).getByRole('button', { name: 'Use the defaults' }));
    expect(maxInput().value).toBe('60');

    save();
    await waitFor(() => expect(mockUpdateTank).toHaveBeenCalledTimes(1));
    expect(mockUpdateTank.mock.calls[0][1].pumpGuard).toBeNull();
    expect(calibrationLogDetails()).toContain('-> 3% rise in 10 min, max run 60 min');
  });

  it('refuses to save invalid times and writes nothing', () => {
    render(<Configuration />);
    fireEvent.change(maxInput(), { target: { value: '8' } });
    expect(within(section()).getByRole('alert')).toHaveTextContent('Maximum run time must be longer than the rise time');
    save();
    expect(mockUpdateTank).not.toHaveBeenCalled();
    expect(mockUpdateConfig).not.toHaveBeenCalled();
  });

  it('is read-only for non-admins', () => {
    mockRole = 'worker';
    render(<Configuration />);
    expect(riseInput()).toBeDisabled();
    expect(maxInput()).toBeDisabled();
  });
});

// --- Database rules and firmware ------------------------------------------------

const repoPath = (rel: string) =>
  [path.resolve(process.cwd(), rel), path.resolve(process.cwd(), '..', rel)].find(p => fs.existsSync(p))!;

describe('database rules: pumpGuard', () => {
  it('admin only, all three values, the same limits as the web app', () => {
    const tank = JSON.parse(fs.readFileSync(repoPath('backend/cloud/database.rules.json'), 'utf8')).rules.tanks.$tankId;
    const rule: string = tank.pumpGuard['.validate'];
    expect(rule).toContain("=== 'admin'");
    expect(rule).toContain("newData.hasChildren(['noRiseMinutes', 'minRisePercent', 'maxRunMinutes'])");
    expect(rule).toContain("newData.child('noRiseMinutes').val() >= 2 && newData.child('noRiseMinutes').val() <= 240");
    expect(rule).toContain("newData.child('minRisePercent').val() >= 3 && newData.child('minRisePercent').val() <= 20");
    expect(rule).toContain("newData.child('maxRunMinutes').val() >= 5 && newData.child('maxRunMinutes').val() <= 1440");
    expect(rule).toContain("newData.child('maxRunMinutes').val() > newData.child('noRiseMinutes').val()");
    expect(tank.pumpGuard.$other['.validate']).toContain("$other === 'maxRunMinutes'");
  });
});

describe('Firmware: dry-run guard times from tanks/{id}/pumpGuard (all sketches)', () => {
  const SKETCHES = ['esp32_firmware.ino', 'tank2/tank2.ino', 'tank3/tank3.ino', 'tank4/tank4.ino'];
  for (const sketch of SKETCHES) {
    const source = fs.readFileSync(path.join(repoPath('backend/firmware'), sketch), 'utf8');

    it(`${sketch}: reads the three values, checks the same limits and falls back to the defaults`, () => {
      expect(source).toContain('getFloatFromJson(payload, "noRiseMinutes")');
      expect(source).toContain('getFloatFromJson(payload, "minRisePercent")');
      expect(source).toContain('getFloatFromJson(payload, "maxRunMinutes")');
      expect(source).toContain('guardNoRise >= 2 && guardNoRise <= 240 && guardRise >= 3');
      expect(source).toContain('guardRise <= 20 && guardMaxRun >= 5 && guardMaxRun <= 1440');
      expect(source).toContain('guardMaxRun > guardNoRise');
      expect(source).toMatch(/:\s+PUMP_NO_RISE_TIMEOUT_MS;/);
      expect(source).toMatch(/:\s+PUMP_MAX_RUN_MS;/);
    });

    it(`${sketch}: the guard uses the values in use, not the defaults`, () => {
      expect(source).toContain('pumpRiseRefLevel + pumpMinRisePercent');
      expect(source).toContain('now - pumpRunStartMs >= pumpMaxRunMs');
      expect(source).toContain('now - pumpRiseRefMs >= pumpNoRiseTimeoutMs');
      expect(source).not.toMatch(/>= PUMP_(MAX_RUN_MS|NO_RISE_TIMEOUT_MS)\)/);
    });
  }
});
