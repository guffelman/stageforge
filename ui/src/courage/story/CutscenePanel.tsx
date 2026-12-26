import Empty from "../../controls/Empty";
import Icon, {COLORS} from "../../controls/Icon";
import OnOff from "../../controls/OnOff";
import PageList from "../../controls/PageList";
import type {PanelProps} from "../../controls/panel";
import Row from "../../controls/Row";
import {swapped} from "../../controls/StepCard";
import TextField from "../../controls/TextField";
import LeadsTo from "../../object/LeadsTo";
import type {Cutscene, Send} from "../../state/protocol";
import {useGoTo, useLatest, usePlace} from "../../state/store";
import {objectTitle, stageTitle} from "../names";
import {CUTSCENES, cutscenePlace, freeCutscene, startsScene} from "./cutscenes";
import ShotCard from "./ShotCard";

const HEAD = 36;

interface EditorProps {
  scene: Cutscene;
  height: number;
  onChange: (part: Partial<Cutscene>) => void;
  onRemove: () => void;
  send: Send;
}

function Starter({scene: {number, stage}, send}: Pick<EditorProps, "scene" | "send">) {
  const {stage: open, objects} = useLatest("scene");
  if (stage !== open) {
    return (
      <button className="link centered" onClick={() => send({type: "open", stage})}>
        {`Open ${stageTitle(stage)} to change its views`}
      </button>
    );
  }
  const starter = objects.find((object) => startsScene(object, number));
  if (starter === undefined) return <span className="quiet">Place a Cutscene spot and pick this under Event</span>;
  return (
    <button className="link centered" onClick={() => send({type: "select", id: starter.id, frame: true})}>
      {`Started by ${objectTitle(starter)}`}
    </button>
  );
}

function Ending({scene: {stage, next}, onChange, send}: Pick<EditorProps, "scene" | "onChange" | "send">) {
  return (
    <div className="step">
      <Row label="Goes on elsewhere">
        <OnOff on={next !== undefined} onChange={(on) => onChange({next: on ? {stage, room: 0, spawn: 0} : undefined})} />
      </Row>
      {next !== undefined && <LeadsTo place={next} onChange={(place) => onChange({next: place})} send={send} />}
    </div>
  );
}

function Editor({scene, height, onChange, onRemove, send}: EditorProps) {
  const {shown} = useLatest("preview");
  const {name, number, shots} = scene;
  const playing = shown?.number === number ? shown.shot : null;
  return (
    <div className="column grow">
      <div className="panel-bar">
        <div className="talk-name">
          <TextField value={name} onCommit={(next) => next.trim() !== "" && onChange({name: next.trim()})} />
        </div>
        <button
          className="action primary"
          onClick={() => send(playing === null ? {type: "previewScene", number} : {type: "stopPreview"})}
        >
          <Icon name={playing === null ? "play" : "stop"} size={11} />
          <span>{playing === null ? "Preview" : "Stop"}</span>
        </button>
        <span className="quiet">{`Number ${number}`}</span>
        <Starter scene={scene} send={send} />
        <div className="grow" />
        <button className="action" onClick={onRemove}>Remove</button>
      </div>
      <div className="talk-page" style={{height: height - HEAD}}>
        <div className="steps shots">
          {shots.map((shot, at) => (
            <ShotCard
              key={at}
              shot={shot}
              number={number}
              at={at}
              count={shots.length}
              playing={playing === at}
              send={send}
              onChange={(next) => onChange({shots: shots.with(at, next)})}
              onMove={(to) => onChange({shots: swapped(shots, at, to)})}
              onRemove={() => onChange({shots: shots.toSpliced(at, 1)})}
            />
          ))}
          <div className="actions">
            <button className="action" onClick={() => send({type: "addShot", number})}>
              <Icon name="add" size={12} />
              <span>Add a shot from this view</span>
            </button>
          </div>
          <Ending scene={scene} onChange={onChange} send={send} />
        </div>
      </div>
    </div>
  );
}

export default function CutscenePanel({height, send}: PanelProps) {
  const {cutscenes} = useLatest("cutscenes");
  const place = usePlace("cutscenes");
  const goTo = useGoTo();
  const at = Math.max(0, cutscenes.findIndex(({number}) => cutscenePlace(number) === place));
  const shown = cutscenes[at];
  const change = (next: Cutscene[]) => send({type: "editCutscenes", cutscenes: next});
  const create = (name: string) => {
    const number = freeCutscene(cutscenes);
    if (number === undefined) return;
    send({type: "newCutscene", name, number});
    goTo(cutscenePlace(number));
  };
  return (
    <div className="settings" style={{height}}>
      <PageList
        pages={cutscenes}
        shown={shown?.number}
        placeOf={cutscenePlace}
        icon="scene"
        color={COLORS.actor}
        title="New cutscene"
        onCreate={create}
      />
      {shown === undefined ? (
        <Empty icon="scene" text="Fly to a view, then make a cutscene that starts there" height={height} />
      ) : (
        <Editor
          key={shown.number}
          scene={shown}
          send={send}
          height={height}
          onChange={(part) => change(cutscenes.with(at, {...shown, ...part}))}
          onRemove={() => {
            change(cutscenes.toSpliced(at, 1));
            goTo(CUTSCENES);
          }}
        />
      )}
    </div>
  );
}
