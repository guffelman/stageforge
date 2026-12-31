import {useMemo, useState} from "react";

import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import OnOff from "../controls/OnOff";
import type {PanelProps} from "../controls/panel";
import Search from "../controls/Search";
import {usePages} from "../state/pages";
import type {MarkerKind, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import {countOf} from "./looks";
import MarkerIcon from "./MarkerIcon";
import MarkerLine from "./MarkerLine";

const ROW = 26;
const HEAD = 72;
const LEAST = 140;
const KINDS_SHARE = 0.5;

interface Group {
  title: string;
  kinds: number[];
}
type Row = {group: Group} | {kind: number};

const groupsOf = (kinds: MarkerKind[]): Group[] => {
  const out = new Map<string, number[]>();
  kinds.forEach(({group}, at) => out.set(group, [...(out.get(group) ?? []), at]));
  return [...out].map(([title, members]) => ({title, kinds: members}));
};

function Kinds({kinds, countOfKind, opened, shown, height, onOpen, onShow, send}: {
  kinds: MarkerKind[];
  countOfKind: (kind: number) => number;
  opened: string | null;
  shown: number | null;
  height: number;
  onOpen: (group: string | null) => void;
  onShow: (kind: number | null) => void;
  send: Send;
}) {
  const rows = useMemo(
    () => groupsOf(kinds).flatMap((group): Row[] => [{group}, ...(group.title === opened ? group.kinds.map((kind) => ({kind})) : [])]),
    [kinds, opened],
  );
  const turn = (which: number[], on: boolean) => send({type: "turnMarkers", kinds: which, on});
  return (
    <List items={rows} row={ROW} height={Math.min(rows.length * ROW, height)} keyOf={(row) => ("group" in row ? row.group.title : row.kind)}>
      {(row) => {
        if ("group" in row) {
          const {title, kinds: members} = row.group;
          const isOpen = title === opened;
          const on = members.filter((at) => kinds[at]?.on).length;
          const count = members.reduce((total, at) => total + countOfKind(at), 0);
          return (
            <div className="line marker-group" onClick={() => onOpen(isOpen ? null : title)}>
              <Icon name={isOpen ? "closed" : "open"} size={9} color={COLORS.quiet} />
              <span className="line-name">{title}</span>
              <div className="grow" />
              <span className="quiet">{on > 0 && on < members.length ? `${on} of ${members.length} kinds, ${count.toLocaleString()}` : count.toLocaleString()}</span>
              <div onClick={(event) => event.stopPropagation()}>
                <OnOff on={on > 0} onChange={(next) => turn(members, next)} />
              </div>
            </div>
          );
        }
        const kind = kinds[row.kind];
        if (kind === undefined) return null;
        return (
          <div className={row.kind === shown ? "line marker-kind chosen" : "line marker-kind"} onClick={() => onShow(row.kind === shown ? null : row.kind)}>
            <MarkerIcon kind={kind} size={20} />
            <span className={kind.on ? "line-name" : "line-name quiet"}>{kind.title}</span>
            <div className="grow" />
            <span className="quiet">{countOfKind(row.kind).toLocaleString()}</span>
            <div onClick={(event) => event.stopPropagation()}>
              <OnOff on={kind.on} onChange={(next) => turn([row.kind], next)} />
            </div>
          </div>
        );
      }}
    </List>
  );
}

export default function MarkersPanel({height, send}: PanelProps) {
  const {kinds, reading, problem} = useLatest("markers");
  const {marker: chosen} = useLatest("marker");
  const [words, setWords] = useState("");
  const [opened, setOpened] = useState<string | null>(null);
  const [shown, setShown] = useState<number | null>(null);
  const query = {words, ...(shown !== null ? {kind: shown, includesHidden: true} : opened !== null ? {group: opened} : {})};
  const matches = usePages("markerCounts", {words}, send, kinds.length > 0 && words !== "");
  const rows = usePages("markers", query, send, kinds.length > 0);
  const room = Math.max(LEAST, (height - HEAD) * KINDS_SHARE);
  const count = groupsOf(kinds).length + (opened === null ? 0 : kinds.filter(({group}) => group === opened).length);
  const kindsHeight = Math.min(count * ROW, room);
  if (reading) return <span className="note layer-note">Reading the markers</span>;
  return (
    <div className="column">
      <div className="world-tree-head">
        <Search hint="Search the markers" value={words} onChange={setWords} />
      </div>
      {problem !== "" && <span className="note problem">{problem}</span>}
      <Kinds
        kinds={kinds}
        countOfKind={(kind) => (words === "" ? undefined : matches.at(kind)) ?? kinds[kind]?.count ?? 0}
        opened={opened}
        shown={shown}
        height={kindsHeight}
        onOpen={(group) => {
          setOpened(group);
          setShown(null);
        }}
        onShow={setShown}
        send={send}
      />
      <div className="line stage-heading layer-heading">{countOf(rows.total, "marker")}</div>
      <List items={rows} row={ROW} height={Math.max(LEAST, height - HEAD - kindsHeight)} keyOf={({marker}) => marker}>
        {(row) => <MarkerLine row={row} kind={kinds[row.kind]} isChosen={chosen?.marker === row.marker} send={send} />}
      </List>
    </div>
  );
}
