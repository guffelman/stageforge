import type {MarkerKind, MarkerRow, Send} from "../state/protocol";
import MarkerIcon from "./MarkerIcon";

interface Props {
  row: MarkerRow;
  kind: MarkerKind | undefined;
  isChosen: boolean;
  send: Send;
}

export default function MarkerLine({row, kind, isChosen, send}: Props) {
  return (
    <div className={isChosen ? "line marker-line chosen" : "line marker-line"} onClick={() => send({type: "selectMarker", marker: row.marker, go: true})}>
      {kind !== undefined && <MarkerIcon kind={kind} row={row} size={20} />}
      <span className="line-name">{row.title}</span>
      <div className="grow" />
      <span className="quiet marker-line-kind">{kind?.title ?? ""}</span>
    </div>
  );
}
