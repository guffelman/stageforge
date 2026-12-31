import {useMemo} from "react";

import Empty from "../controls/Empty";
import Icon, {COLORS} from "../controls/Icon";
import List from "../controls/List";
import type {PanelProps} from "../controls/panel";
import {groupOf, GROUPS, objectTitle, roomTitle, stageTitle} from "../courage";
import type {ListedObject} from "../state/protocol";
import {useLatest} from "../state/store";
import WorldChanges from "../world/WorldChanges";
import {usePlaceWord} from "../stage/placeWord";
import {useHasRooms} from "../stage/Rooms";

const FOOT = 40;
const TOLD = {changed: "Changed", added: "Added", removed: "Removed"} as const;
type Told = keyof typeof TOLD;
type ChangeRow = {key: string; heading: string} | {key: string; object: ListedObject; told: Told};

function rowsOf(told: Told, objects: ListedObject[]): ChangeRow[] {
  if (objects.length === 0) return [];
  return [
    {key: told, heading: `${TOLD[told]} (${objects.length})`},
    ...objects.map((object) => ({key: `${told} ${object.id}`, object, told})),
  ];
}

function StageChanges({height, send}: PanelProps) {
  const {stage, objects, removed} = useLatest("scene");
  const {own} = useLatest("stages");
  const word = usePlaceWord();
  const hasRooms = useHasRooms();
  const {selected} = useLatest("state");
  const rows = useMemo(
    () => [
      ...rowsOf("changed", objects.filter(({change}) => change === "changed")),
      ...rowsOf("added", objects.filter(({change}) => change === "added")),
      ...rowsOf("removed", removed),
    ],
    [objects, removed],
  );
  const ids = rows.flatMap((row) => ("object" in row ? [row.object.id] : []));
  if (own.includes(stage)) return <Empty icon="stage" text={`This ${word.one} is all yours. Open one of the game's ${word.many} to see what you changed in it`} height={height} />;
  if (rows.length === 0) return <Empty icon="check" text={`${stageTitle(stage)} is still as it is in the game`} height={height} />;
  return (
    <div className="column">
      <List items={rows} height={height - FOOT} keyOf={({key}) => key}>
        {(row) => {
          if ("heading" in row) return <div className="line stage-heading">{row.heading}</div>;
          const {object, told} = row;
          const {icon, color} = GROUPS[groupOf(object.name, object.kind)];
          return (
            <div
              className={object.id === selected?.id ? "line chosen" : "line"}
              style={{paddingLeft: 12}}
              onClick={() => told !== "removed" && send({type: "select", id: object.id, frame: true})}
            >
              <Icon name={icon} size={13} color={told === "removed" ? COLORS.faint : color} />
              <span className={told === "removed" ? "line-name quiet" : "line-name"}>{objectTitle(object)}</span>
              {hasRooms && <span className="quiet">{roomTitle(stage, object.room)}</span>}
              <div className="grow" />
              <button
                className="link"
                onClick={(event) => {
                  event.stopPropagation();
                  send({type: "putBack", ids: [object.id]});
                }}
              >
                {told === "added" ? "Remove" : "Put back"}
              </button>
            </div>
          );
        }}
      </List>
      <div className="changes-foot">
        <button className="action" onClick={() => send({type: "putBack", ids})}>
          Put everything back
        </button>
      </div>
    </div>
  );
}

export default function ChangesPanel(props: PanelProps) {
  const {open: isWorld} = useLatest("world");
  return isWorld ? <WorldChanges {...props} /> : <StageChanges {...props} />;
}
