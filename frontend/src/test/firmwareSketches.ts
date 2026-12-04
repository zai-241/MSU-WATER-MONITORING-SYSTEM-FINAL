/**
 * Reads a firmware sketch the way the Arduino IDE builds it: the main .ino first, then
 * every other .ino tab in the same folder in name order (a01_pins.ino ... a10_tasks_setup.ino).
 * Each sketch is named by its main tab, relative to backend/firmware.
 */
import fs from 'node:fs';
import path from 'node:path';

/** backend/firmware, whether the tests run from the repo root or from frontend/ */
export const firmwareDir = [
  path.resolve(process.cwd(), 'backend/firmware'),
  path.resolve(process.cwd(), '../backend/firmware'),
].find(p => fs.existsSync(p))!;

/** Tank 1 is kept twice with the same tabs: in backend/firmware/ and in esp32_firmware/
 *  (the folder the Arduino IDE opens, since a main tab must match its folder's name). */
export const SKETCHES = [
  'esp32_firmware.ino',
  'esp32_firmware/esp32_firmware.ino',
  'tank2/tank2.ino',
  'tank3/tank3.ino',
  'tank4/tank4.ino',
];

/** The .ino files of a sketch in build order: main tab, then the others by name. */
export const sketchTabs = (sketch: string): string[] => {
  const dir = path.join(firmwareDir, path.dirname(sketch));
  const main = path.basename(sketch);
  const others = fs.readdirSync(dir).filter(f => f.endsWith('.ino') && f !== main).sort();
  return [main, ...others].map(f => path.join(dir, f));
};

/** The whole sketch text: every tab joined in build order. */
export const readSketch = (sketch: string): string =>
  sketchTabs(sketch).map(f => fs.readFileSync(f, 'utf8')).join('\n');
