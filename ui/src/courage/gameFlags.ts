import type {GameFlags} from "../state/protocol";

const WORD = 16;
export const FIRST_ROOM_SWITCH = 192;
export const LAST_SWITCH = 240;

export function isEventOn({events}: GameFlags, flag: number): boolean {
  const byte = flag >> 8;
  const word = events[byte >> 1] ?? 0;
  return (((byte % 2 === 0 ? word : word >> 8) & 0xff) & flag) !== 0;
}

export function isSwitchOn({switches, room}: GameFlags, number: number, inRoom: number): boolean | null {
  if (number >= LAST_SWITCH || (number >= FIRST_ROOM_SWITCH && inRoom !== room)) return null;
  return (((switches[Math.floor(number / WORD)] ?? 0) >> (number % WORD)) & 1) === 1;
}
