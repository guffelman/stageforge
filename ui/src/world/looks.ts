import {COLORS, iconNamed, type IconName} from "../controls/Icon";
import type {ChangeRow, Triple} from "../state/protocol";

const KIND_COLORS = [COLORS.actor, COLORS.stage, COLORS.chest, COLORS.door, COLORS.path, COLORS.area, COLORS.water, COLORS.exit];
const FULL = 255;

export const TOLD_COLORS: Record<ChangeRow["told"], string> = {added: COLORS.arrival, changed: COLORS.path, removed: COLORS.remove};

export function lookOf(icon: string | undefined): {icon: IconName; color: string} {
  const sum = [...(icon ?? "")].reduce((total, letter) => total * 31 + letter.charCodeAt(0), 0);
  return {icon: iconNamed(icon, "box"), color: KIND_COLORS[sum % KIND_COLORS.length] ?? COLORS.actor};
}

export const colorOf = (color: Triple) => `rgb(${color.map((part) => Math.round(part * FULL)).join(", ")})`;

export function farAway(meters: number): string {
  return meters < 1000 ? `${Math.round(meters)} m` : `${(meters / 1000).toFixed(1)} km`;
}

export const countOf = (count: number, one: string, many = `${one}s`) => `${count.toLocaleString()} ${count === 1 ? one : many}`;
export const pictureOf = (file: string) => `worlds/${file}`;
export const sizeText = (size: Triple) => (size.some((side) => side > 0) ? `${size.map((side) => side.toFixed(1)).join(" x ")} m` : "");
