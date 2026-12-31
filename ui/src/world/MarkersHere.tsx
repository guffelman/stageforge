import List from "../controls/List";
import Popover from "../controls/Popover";
import {usePages} from "../state/pages";
import type {MarkerGroup, MarkerKind, Send} from "../state/protocol";
import {countOf} from "./looks";
import MarkerLine from "./MarkerLine";

const WIDTH = 300;
const ROW = 26;
const MOST = 8;
const HEAD = 34;
const EDGE = 0.01;

interface Props {
  group: MarkerGroup;
  kinds: MarkerKind[];
  left: number;
  top: number;
  width: number;
  height: number;
  onClose: () => void;
  send: Send;
}

export default function MarkersHere({group, kinds, left, top, width, height, onClose, send}: Props) {
  const [west, north, east, south] = group.around;
  const rows = usePages("markersHere", {within: [west - EDGE, north - EDGE, east + EDGE, south + EDGE]}, send);
  const listHeight = Math.min(group.count, MOST) * ROW;
  const place = {left: Math.max(0, Math.min(left + 18, width - WIDTH)), top: Math.max(0, Math.min(top, height - listHeight - HEAD)), width: WIDTH};
  return (
    <Popover className="markers-here" onClose={onClose}>
      <div style={place} className="markers-here-box">
        <div className="line stage-heading">{`${countOf(group.count, "marker")} at this place`}</div>
        <List items={rows} row={ROW} height={listHeight} keyOf={({marker}) => marker}>
          {(row) => <MarkerLine row={row} kind={kinds[row.kind]} isChosen={false} send={(command) => { onClose(); send(command); }} />}
        </List>
      </div>
    </Popover>
  );
}
