import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import MarkerIcon from "./MarkerIcon";

const SIZE = 26;
const CHOSEN_SIZE = 32;

export default function ViewMarkers({send}: {send: Send}) {
  const {markers} = useLatest("viewMarkers");
  const {kinds} = useLatest("markers");
  const {marker: chosen} = useLatest("marker");
  return (
    <>
      {markers.map((row) => {
        const kind = kinds[row.kind];
        const isChosen = chosen?.marker === row.marker;
        const size = isChosen ? CHOSEN_SIZE : SIZE;
        return kind === undefined ? null : (
          <div key={row.marker} className="view-marker" style={{left: row.left - size / 2, top: row.top - size / 2}} onClick={() => send({type: "selectMarker", marker: row.marker})}>
            <MarkerIcon kind={kind} row={row} size={size} isChosen={isChosen} />
            {isChosen && <span className="view-marker-name">{row.title}</span>}
          </div>
        );
      })}
    </>
  );
}
