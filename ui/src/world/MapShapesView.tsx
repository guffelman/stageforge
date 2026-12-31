import {memo, useMemo} from "react";

import type {MapShape, Triple} from "../state/protocol";
import {colorOf} from "./looks";

const DOT = 0.01;
const LINE_WIDTH = 2;
const DOT_WIDTH = 7;
const CHOSEN = 2;

function pathOf(shapes: MapShape[], left: number, top: number): string {
  const spot = ([x, z]: [number, number]) => `${(x - left).toFixed(1)} ${(z - top).toFixed(1)}`;
  return shapes
    .flatMap(({points: [first, ...rest], closed}) => {
      if (first === undefined) return [];
      if (rest.length === 0) return [`M${spot(first)}h${DOT}`];
      return [`M${spot(first)}${rest.map((point) => `L${spot(point)}`).join("")}${closed ? "Z" : ""}`];
    })
    .join("");
}

interface Props {
  shapes: MapShape[];
  chosen: string | null;
  color: Triple;
  left: number;
  top: number;
  scale: number;
}

export default memo(function MapShapesView({shapes, chosen, color, left, top, scale}: Props) {
  const paint = colorOf(color);
  const paths = useMemo(() => {
    const [dots, lines, areas] = [
      shapes.filter(({points}) => points.length === 1),
      shapes.filter(({points, closed}) => points.length > 1 && !closed),
      shapes.filter(({points, closed}) => points.length > 1 && closed),
    ];
    return {dots: pathOf(dots, left, top), lines: pathOf(lines, left, top), areas: pathOf(areas, left, top)};
  }, [shapes, left, top]);
  const marked = useMemo(() => shapes.filter(({id}) => id === chosen), [shapes, chosen]);
  const isDot = marked[0]?.points.length === 1;
  return (
    <>
      {paths.areas !== "" && <path d={paths.areas} fill={paint} fillOpacity={0.1} stroke={paint} strokeWidth={LINE_WIDTH / scale} />}
      {paths.lines !== "" && <path d={paths.lines} fill="none" stroke={paint} strokeWidth={LINE_WIDTH / scale} strokeLinejoin="round" />}
      {paths.dots !== "" && <path d={paths.dots} fill="none" stroke={paint} strokeWidth={DOT_WIDTH / scale} strokeLinecap="round" />}
      {marked.length > 0 && (
        <path d={pathOf(marked, left, top)} fill="none" stroke="#ffffff" strokeWidth={((isDot ? DOT_WIDTH : LINE_WIDTH) + CHOSEN) / scale} strokeLinecap="round" strokeLinejoin="round" />
      )}
    </>
  );
});
