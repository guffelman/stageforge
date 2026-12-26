import Empty from "../../controls/Empty";
import {COLORS} from "../../controls/Icon";
import PageList from "../../controls/PageList";
import type {PanelProps} from "../../controls/panel";
import Row from "../../controls/Row";
import TextField from "../../controls/TextField";
import type {Mission, Send} from "../../state/protocol";
import {useGoTo, useLatest, usePlace} from "../../state/store";
import {newPiece} from "../modMenu";
import {missionPlace, MISSIONS, newMission} from "./missions";
import MissionSteps from "./MissionSteps";

const HEAD = 36;

function ListHint({send}: {send: Send}) {
  const {menu} = useLatest("menu");
  const {pieces} = menu;
  if (pieces.length === 0 || pieces.some(({kind}) => kind === "missions")) return null;
  const add = () => send({type: "editMenu", menu: {...menu, pieces: [newPiece(pieces, "missions"), ...pieces]}});
  return <button className="link centered" onClick={add}>Show the missions in your menu</button>;
}

interface EditorProps {
  mission: Mission;
  height: number;
  onChange: (part: Partial<Mission>) => void;
  onRemove: () => void;
  send: Send;
}

function Editor({mission: {name, key, steps}, height, onChange, onRemove, send}: EditorProps) {
  return (
    <div className="column grow">
      <div className="panel-bar">
        <div className="talk-name">
          <TextField value={name} onCommit={(next) => next.trim() !== "" && onChange({name: next.trim()})} />
        </div>
        <span className="quiet">Start it from a conversation, an item, a menu button or a script</span>
        <ListHint send={send} />
        <div className="grow" />
        <button className="action" onClick={onRemove}>Remove</button>
      </div>
      <div className="talk-page" style={{height: height - HEAD}}>
        <div className="steps">
          <Row label="In scripts">
            <TextField value={key} onCommit={(next) => onChange({key: next.trim()})} />
          </Row>
          <MissionSteps steps={steps} onChange={(next) => onChange({steps: next})} />
        </div>
      </div>
    </div>
  );
}

export default function MissionsPanel({height, send}: PanelProps) {
  const {missions} = useLatest("missions");
  const {stage} = useLatest("scene");
  const place = usePlace("missions");
  const goTo = useGoTo();
  const at = Math.max(0, missions.findIndex(({number}) => missionPlace(number) === place));
  const shown = missions[at];
  const change = (next: Mission[]) => send({type: "editMissions", missions: next});
  const create = (name: string) => {
    const mission = newMission(missions, name, stage);
    if (mission === null) return;
    change([...missions, mission]);
    goTo(missionPlace(mission.number));
  };
  return (
    <div className="settings" style={{height}}>
      <PageList
        pages={missions}
        shown={shown?.number}
        placeOf={missionPlace}
        icon="check"
        color={COLORS.arrival}
        title="New mission"
        onCreate={create}
      />
      {shown === undefined ? (
        <Empty icon="check" text="Make side missions: steps to do, one after the other, each with a reward" height={height} />
      ) : (
        <Editor
          key={shown.number}
          mission={shown}
          send={send}
          height={height}
          onChange={(part) => change(missions.with(at, {...shown, ...part}))}
          onRemove={() => {
            change(missions.toSpliced(at, 1));
            goTo(MISSIONS);
          }}
        />
      )}
    </div>
  );
}
