import type {Area, Side} from "./workspaces";

const SPLITTER = 4;
const MIN_SIDE = 180;
const MIN_BOTTOM = 110;
const MIN_VIEW = 240;
const DROP = 90;

export interface Box {
  x: number;
  y: number;
  width: number;
  height: number;
}
export type Boxes = Record<Area, Box>;

const clamp = (value: number, low: number, high: number) => Math.max(low, Math.min(value, Math.max(low, high)));

export function isIn({x, y, width, height}: Box, at: {x: number; y: number}) {
  return at.x >= x && at.x < x + width && at.y >= y && at.y < y + height;
}

export function fitSizes({width, height}: Box, sizes: Record<Side, number>): Record<Side, number> {
  const widest = (width - MIN_VIEW) / 2;
  return {
    left: clamp(sizes.left, MIN_SIDE, widest),
    right: clamp(sizes.right, MIN_SIDE, widest),
    bottom: clamp(sizes.bottom, MIN_BOTTOM, height - MIN_VIEW),
  };
}

export function areaBoxes({x, y, width, height}: Box, sizes: Record<Side, number>, has: Record<Side, boolean>): Boxes {
  const taken = (side: Side) => (has[side] ? sizes[side] + SPLITTER : 0);
  const [left, right, bottom] = [taken("left"), taken("right"), taken("bottom")];
  const upper = height - bottom;
  return {
    left: {x, y, width: sizes.left, height: upper},
    center: {x: x + left, y, width: width - left - right, height: upper},
    right: {x: x + width - sizes.right, y, width: sizes.right, height: upper},
    bottom: {x, y: y + height - sizes.bottom, width, height: sizes.bottom},
  };
}

export function dropBoxes(whole: Box, boxes: Boxes, has: Record<Side, boolean>): Boxes {
  const {center} = boxes;
  return {
    center,
    left: has.left ? boxes.left : {...center, width: DROP},
    right: has.right ? boxes.right : {...center, x: center.x + center.width - DROP, width: DROP},
    bottom: has.bottom ? boxes.bottom : {...whole, y: whole.y + whole.height - DROP, height: DROP},
  };
}

export function splitterPlace(side: Side, {x, y, width, height}: Box) {
  switch (side) {
    case "left": return {left: x + width, top: y, height};
    case "right": return {left: x - SPLITTER, top: y, height};
    case "bottom": return {left: x, top: y - SPLITTER, width};
  }
}
