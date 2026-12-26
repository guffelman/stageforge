import Animations from "./Animations";
import {bitsOf, isCheck} from "./checks";
import Connections from "./Connections";
import ExitSection from "./ExitSection";
import FlameSection from "./FlameSection";
import {groupOf, GROUPS} from "./groups";
import HappenSection from "./HappenSection";
import KeepPrefab from "./KeepPrefab";
import {KIND_NAMES} from "./kinds";
import LampSection from "./LampSection";
import LiveScripts from "./LiveScripts";
import LiveState from "./LiveState";
import {objectTitle, roomTitle, versionTitle} from "./names";
import type {Edit, SceneObject, Send} from "./protocol";
import ModelFiles from "./ModelFiles";
import PathSection from "./PathSection";
import Row from "./Row";
import Script from "./Script";
import Section from "./Section";
import SelectionActions from "./SelectionActions";
import SettingsSection from "./SettingsSection";
import Subject from "./Subject";
import {useLatest} from "./store";
import TextField from "./TextField";
import Transform from "./Transform";
import UseSection from "./UseSection";

function Head({object, edit, send}: {object: SceneObject; edit: (change: Edit) => void; send: Send}) {
  const {name, kind, row} = object;
  const title = objectTitle(object);
  const {icon, color} = GROUPS[groupOf(name, kind)];
  if (row || kind === "pathPoint") return <Subject icon={icon} color={color} title={title} note={KIND_NAMES[kind].one} />;
  return (
    <>
      <Subject icon={icon} color={color} title={title} note={KIND_NAMES[kind].one}>
        <SelectionActions send={send} />
      </Subject>
      <div className="section-body">
        <Row label="Name">
          <TextField value={name} onCommit={(next) => edit({name: next})} />
        </Row>
        {object.change === "changed" && (
          <Row label="From the game">
            <button className="link" onClick={() => send({type: "putBack", ids: [object.id]})}>
              Put it back as it was
            </button>
          </Row>
        )}
        {isOwnModel(object) && (
          <Row label="Shape">
            <button className="link" onClick={() => send({type: "editInBlender", id: object.id})}>
              Edit in Blender
            </button>
          </Row>
        )}
        {isCheck(object) && (
          <Row label="In the game">
            <button className="link" onClick={() => send({type: "testObject", id: object.id, bits: bitsOf(object)})}>
              Test it as if it was never taken
            </button>
          </Row>
        )}
      </div>
    </>
  );
}

const isOwnModel = ({kind, model}: SceneObject) => (kind === "model" || kind === "creature") && !model.endsWith(".land");

const FLOOR_MEANING = "The ground itself leads here. Changing it moves every piece of ground that uses this exit";
const NUMBER_MEANING = "People, events and the story use this exit by its number. Boxes and doors keep their own";

export default function Inspector({object, send}: {object: SceneObject; send: Send}) {
  const {stage} = useLatest("scene");
  const {id, room, exit, layer: version} = object;
  const isCreature = object.kind === "creature";
  const isModel = object.kind === "model" || isCreature;
  const isRow = object.row;
  const isPoint = object.kind === "pathPoint";
  const isActor = !isModel && !isRow && !isPoint && object.lamp === null;
  const edit = (change: Edit) => send({type: "edit", id, ...change});

  return (
    <div className="inspector">
      <Head object={object} edit={edit} send={send} />
      <HappenSection object={object} send={send} />
      {isRow && <span className="note">{object.placed ? FLOOR_MEANING : NUMBER_MEANING}</span>}
      {!isRow && <Transform object={object} isModel={isModel} edit={edit} />}
      {isModel && !object.isRoom && <UseSection use={object.use} onChange={(use) => edit({use})} />}
      {object.lamp !== null && <LampSection lamp={object.lamp} onChange={(lamp, preview) => edit({lamp, preview})} />}
      {object.flame !== null && <FlameSection flame={object.flame} onChange={(flame, preview) => edit({flame, preview})} />}
      {exit !== null && <ExitSection exit={exit} send={send} onChange={(next) => edit({exit: next})} />}
      {object.modelFiles.length > 0 && <ModelFiles files={object.modelFiles} send={send} />}
      <Animations send={send} />
      {(isActor || isCreature) && <Script object={object} send={send} />}
      {isActor && <LiveScripts send={send} />}
      {isPoint && <PathSection object={object} edit={edit} />}
      {object.sources !== null && <Connections id={id} sources={object.sources} send={send} />}
      {isActor && <SettingsSection object={object} edit={edit} send={send} />}
      {isActor && <LiveState send={send} />}
      {(isModel || isActor) && <KeepPrefab send={send} />}
      <Section title="Details">
        <Row label={isModel ? "File" : "Room"}>
          <span className="line-name">{isModel ? object.model.split("/").pop() : roomTitle(stage, room)}</span>
        </Row>
        {isActor && (
          <Row label="Shown in">
            <span>{version === null ? "Every version" : `Version ${version}  ${versionTitle(stage, room, version)}`}</span>
          </Row>
        )}
      </Section>
    </div>
  );
}
