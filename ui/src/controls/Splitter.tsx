import {followPointer} from "./drag";

interface Props {
  axis: "x" | "y";
  size: number;
  direction: 1 | -1;
  onResize: (size: number) => void;
}

export default function Splitter({axis, size, direction, onResize}: Props) {
  return (
    <div
      className={axis === "x" ? "splitter across" : "splitter down"}
      onPointerDown={(event) =>
        followPointer(event, (dx, dy) => onResize(size + direction * (axis === "x" ? dx : dy)))
      }
    />
  );
}
