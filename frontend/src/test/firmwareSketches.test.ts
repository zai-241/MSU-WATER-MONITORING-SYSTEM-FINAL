/**
 * The firmware is split into tabs (main .ino + a01_pins.ino ... a10_tasks_setup.ino) in each
 * sketch folder. Tank 1 is kept in two places that must stay identical: backend/firmware/ and
 * backend/firmware/esp32_firmware/ (the folder the Arduino IDE opens).
 */
import { describe, it, expect } from 'vitest';
import fs from 'node:fs';
import path from 'node:path';
import { SKETCHES, firmwareDir, sketchTabs } from './firmwareSketches';

const tabNames = (sketch: string) => sketchTabs(sketch).slice(1).map(f => path.basename(f));

describe('Firmware sketch folders', () => {
  it('Tank 1 has the same files in backend/firmware/ and in backend/firmware/esp32_firmware/', () => {
    const copy = path.join(firmwareDir, 'esp32_firmware');
    const inoAt = (dir: string) => fs.readdirSync(dir).filter(f => f.endsWith('.ino')).sort();
    expect(inoAt(copy)).toEqual(inoAt(firmwareDir));
    for (const f of [...inoAt(firmwareDir), 'secrets.example.h']) {
      expect(fs.readFileSync(path.join(copy, f), 'utf8'), f).toBe(fs.readFileSync(path.join(firmwareDir, f), 'utf8'));
    }
  });

  it('every sketch has the same numbered tabs after its main tab', () => {
    const expected = tabNames(SKETCHES[0]);
    expect(expected.length).toBeGreaterThan(0);
    expect(expected.every(name => /^a\d\d_\w+\.ino$/.test(name))).toBe(true);
    for (const sketch of SKETCHES) expect(tabNames(sketch), sketch).toEqual(expected);
  });

  it('each main tab holds TANK_ID, the secrets.h include and sortArray(); no other tab holds the first two', () => {
    for (const sketch of SKETCHES) {
      const [main, ...tabs] = sketchTabs(sketch).map(f => fs.readFileSync(f, 'utf8'));
      expect(main, sketch).toMatch(/^const int TANK_ID = \d+;/m);
      expect(main, sketch).toContain('#include "secrets.h"');
      // The IDE puts its generated prototypes before the main tab's first function; with no
      // function there they land above the #includes and types and the build fails.
      expect(main, sketch).toMatch(/^void sortArray\(float arr\[\], int n\) \{/m);
      for (const tab of tabs) {
        expect(tab).not.toMatch(/^const int TANK_ID = /m);
        expect(tab).not.toContain('#include "secrets.h"');
      }
    }
  });
});
