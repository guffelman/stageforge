import type {MarkerKind, MarkerRow} from "../state/protocol";
import {colorOf, pictureOf} from "./looks";

const PICTURE = 0.66;
const DOT = 0.5;

interface Props {
  kind: MarkerKind;
  row?: MarkerRow | undefined;
  size: number;
  isChosen?: boolean;
}

export default function MarkerIcon({kind, row, size, isChosen = false}: Props) {
  const file = row?.file ?? kind.file;
  const color = colorOf(kind.color);
  const side = Math.round(size * PICTURE);
  const dot = Math.round(size * DOT);
  return (
    <div className="marker-icon" style={{width: size, height: size, borderRadius: size / 2, borderColor: isChosen ? "#ffffff" : color}}>
      {file === null ? (
        <div style={{width: dot, height: dot, borderRadius: dot / 2, background: color}} />
      ) : (
        <img src={pictureOf(file)} style={{width: side, height: side}} />
      )}
    </div>
  );
}
