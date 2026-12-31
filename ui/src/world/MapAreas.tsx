import {useMemo} from "react";

import type {Area, MarkerGroup} from "../state/protocol";
import {boxOf, type MapSize, type MapView, type Square} from "./mapView";

const LEAST = 130;
const MOST = 1.5;
const NO_SIZE = 150;
const HIGH = 22;
const APART = 26;
const LETTER = 7.4;
const TEXT = {inset: 7, top: 4, bottom: 18};
const ICON = {left: 15, right: 15, top: 15, bottom: 15};
const COUNT = {left: 0, right: 32, top: 21, bottom: 5};
const STEPS = [0, 12, 24, 36, 48, 60, 72, 84, 96].flatMap((step) => (step === 0 ? [0] : [step, -step]));
const SHIFTS = STEPS.flatMap((x) => STEPS.map((y) => ({x, y, far: Math.hypot(x, y)}))).sort((a, b) => a.far - b.far);

export interface NamedArea {
  area: number;
  title: string;
  level: number;
  left: number;
  top: number;
  width: number;
}

export function namedAreas(areas: Area[], groups: MarkerGroup[], view: MapView, size: MapSize): NamedArea[] {
  const {west, north} = boxOf(view, size);
  const most = Math.max(size.width, size.height) * MOST;
  const taken: NamedArea[] = [];
  const fits = (one: NamedArea) =>
    taken.every((other) => one.left > other.left + other.width + APART || other.left > one.left + one.width + APART || Math.abs(one.top - other.top) > HIGH + APART);
  const markers = groups.map(({position: [x, , z]}) => ({x: (x - west) * view.scale, y: (z - north) * view.scale}));
  const isFree = ({left, top, width}: NamedArea) =>
    markers.every(({x, y}) =>
      [ICON, COUNT].every(
        (part) => left + TEXT.inset > x + part.right || left + width - TEXT.inset < x - part.left || top + TEXT.top > y + part.bottom || top + TEXT.bottom < y - part.top,
      ),
    );
  const order = areas.map((_, at) => at).sort((a, b) => areas[a]!.level - areas[b]!.level || areas[b]!.size - areas[a]!.size);
  for (const at of order) {
    const {title, level, x, z, size: across} = areas[at]!;
    const wide = Math.max(across, NO_SIZE) * view.scale;
    if (wide < LEAST || wide > most) continue;
    const width = title.length * LETTER + 14;
    const one = {area: at, title, level, width, left: Math.round((x - west) * view.scale - width / 2), top: Math.round((z - north) * view.scale - HIGH / 2)};
    const isInside = one.left > -width && one.top > -HIGH && one.left < size.width && one.top < size.height;
    if (!isInside) continue;
    const places = SHIFTS.filter(({far}) => far < wide / 3)
      .map((shift) => ({...one, left: one.left + shift.x, top: one.top + shift.y}))
      .filter(fits);
    const place = places.find(isFree) ?? (level < 2 ? places[0] : undefined);
    if (place !== undefined) taken.push(place);
  }
  return taken;
}

export function areaAt(named: NamedArea[], x: number, y: number): number | null {
  return named.find(({left, top, width}) => x >= left && x <= left + width && y >= top && y <= top + HIGH)?.area ?? null;
}

type Outlines = [number, number][][];

const pathOf = (outlines: Outlines, {x: left, z: top}: Square) =>
  outlines.map((points) => `M${points.map(([x, z]) => `${Math.round(x - left)} ${Math.round(z - top)}`).join("L")}`).join("");

interface Props {
  areas: Area[];
  named: NamedArea[];
  borders: Outlines[] | null;
  chosen: number | null;
  view: MapView;
  square: Square;
  width: number;
  height: number;
}

export default function MapAreas({areas, named, borders, chosen, view, square, width, height}: Props) {
  const {west, north} = boxOf(view, {width, height});
  const paths = useMemo(() => borders?.map((outlines) => pathOf(outlines, square)) ?? [], [borders, square]);
  const most = Math.max(width, height) * MOST * 2;
  const lined = paths.flatMap((path, at) => {
    const {level, size, x, z} = areas[at]!;
    const wide = size * view.scale;
    const near = size + width / view.scale;
    const isNear = Math.abs(x - view.x) < near && Math.abs(z - view.z) < size + height / view.scale;
    return path !== "" && (at === chosen || (wide > LEAST && wide < most && named.some((one) => one.level === level))) && isNear ? [{path, at, level}] : [];
  });
  return (
    <>
      {lined.length > 0 && (
        <svg className="map-shapes" width={width} height={height} viewBox={`${west - square.x} ${north - square.z} ${width / view.scale} ${height / view.scale}`}>
          {lined.map(({path, at, level}) => (
            <path
              key={at}
              d={path}
              fill="none"
              stroke="#ffffff"
              strokeOpacity={at === chosen ? 0.95 : Math.max(0.25, 0.5 - level * 0.08)}
              strokeWidth={(at === chosen ? 2 : 1) / view.scale}
              strokeLinejoin="round"
            />
          ))}
        </svg>
      )}
      {named.map(({area, title, level, left, top, width: wide}) => (
        <div key={area} className={`map-area level-${Math.min(level, 3)}${area === chosen ? " on" : ""}`} style={{left, top, width: wide}}>
          <span>{title}</span>
        </div>
      ))}
    </>
  );
}
