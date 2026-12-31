import type {MapShapes, TileAt, WorldMap} from "../state/protocol";

export interface MapView {
  x: number;
  z: number;
  scale: number;
}

export interface Point {
  x: number;
  z: number;
}

export interface MapSize {
  width: number;
  height: number;
}

export type Square = NonNullable<WorldMap["square"]>;

const SHARPNESS = 2;
const MOST_TILES = 400;
const RING = 1;
const ROUNDING = 0.001;
const MARGIN = 0.94;
const HIT = 7;

export function wholeView({x, z, size}: Square, {width, height}: MapSize): MapView {
  return {x: x + size / 2, z: z + size / 2, scale: (Math.min(width, height) / size) * MARGIN};
}

export const closestScale = ({lastLevel, tile}: WorldMap, square: Square) => (tile * 2 ** lastLevel) / square.size / SHARPNESS;

export function clampView(view: MapView, map: WorldMap, square: Square, size: MapSize): MapView {
  const keep = (at: number, from: number) => Math.max(from, Math.min(from + square.size, at));
  const least = wholeView(square, size).scale / 2;
  return {x: keep(view.x, square.x), z: keep(view.z, square.z), scale: Math.max(least, Math.min(closestScale(map, square), view.scale))};
}

export function zoomAt(view: MapView, factor: number, dx: number, dy: number, closest: number): MapView {
  const scale = Math.min(closest, view.scale * factor);
  return {x: view.x + dx / view.scale - dx / scale, z: view.z + dy / view.scale - dy / scale, scale};
}

export function boxOf({x, z, scale}: MapView, {width, height}: MapSize) {
  const across = width / 2 / scale;
  const down = height / 2 / scale;
  return {west: x - across, north: z - down, east: x + across, south: z + down};
}

export interface Wanted {
  tiles: TileAt[];
  onScreen: number;
}

function tilesAt(level: number, view: MapView, square: Square, size: MapSize, focus: Point): Wanted {
  const count = 2 ** level;
  const side = square.size / count;
  const {west, north, east, south} = boxOf(view, size);
  const range = (low: number, high: number, start: number) => ({from: Math.floor((low - start) / side), to: Math.floor((high - start) / side)});
  const across = range(west, east, square.x);
  const down = range(north, south, square.z);
  const visible: TileAt[] = [];
  const around: TileAt[] = [];
  for (let y = Math.max(0, down.from - RING); y <= Math.min(count - 1, down.to + RING); ++y) {
    for (let x = Math.max(0, across.from - RING); x <= Math.min(count - 1, across.to + RING); ++x) {
      const isVisible = x >= across.from && x <= across.to && y >= down.from && y <= down.to;
      (isVisible ? visible : around).push([level, x, y]);
    }
  }
  const farness = ([, x, y]: TileAt) => Math.hypot(square.x + (x + 0.5) * side - focus.x, square.z + (y + 0.5) * side - focus.z);
  const nearest = (a: TileAt, b: TileAt) => farness(a) - farness(b);
  return {tiles: [...visible.sort(nearest), ...around.sort(nearest)].slice(0, MOST_TILES), onScreen: visible.length};
}

export function wantedTiles(view: MapView, map: WorldMap, square: Square, size: MapSize, focus: Point): Wanted {
  const sharp = Math.ceil(Math.log2((square.size * view.scale * SHARPNESS) / map.tile) - ROUNDING);
  return tilesAt(Math.max(0, Math.min(map.lastLevel, sharp)), view, square, size, focus);
}

function distanceTo(px: number, pz: number, [ax, az]: [number, number], [bx, bz]: [number, number]): number {
  const [dx, dz] = [bx - ax, bz - az];
  const along = Math.max(0, Math.min(1, ((px - ax) * dx + (pz - az) * dz) / (dx * dx + dz * dz || 1)));
  return Math.hypot(px - ax - along * dx, pz - az - along * dz);
}

export function shapeAt({layers}: MapShapes, x: number, z: number, scale: number): {layer: number; id: string} | null {
  let best: {layer: number; id: string} | null = null;
  let nearest = HIT / scale;
  for (const {layer, shapes} of layers) {
    for (const {id, points, closed} of shapes) {
      points.forEach((point, at) => {
        const next = points[at + 1] ?? (closed ? points[0] : undefined) ?? point;
        const far = distanceTo(x, z, point, next);
        if (far >= nearest) return;
        nearest = far;
        best = {layer, id};
      });
    }
  }
  return best;
}
