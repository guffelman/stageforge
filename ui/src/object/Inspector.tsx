import MaterialSection from "../assets/MaterialSection";
import ModelFiles from "../assets/ModelFiles";
import UseSection from "../assets/UseSection";
import {KIND_NAMES} from "../controls/kinds";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Subject from "../controls/Subject";
import TextField from "../controls/TextField";
import {bitsOf, groupOf, GROUPS, isCheck, objectTitle, roomTitle, versionTitle} from "../courage";
import {useHasRooms} from "../stage/Rooms";
import LiveScripts from "../script/LiveScripts";
import type {Edit, SceneObject, Send} from "../state/protocol";
import {useLatest} from "../state/store";
import Animations from "./Animations";
import Connections from "./Connections";
import ExitSection from "./ExitSection";
import FlameSection from "./FlameSection";
import HappenSection from "./HappenSection";
import KeepPrefab from "./KeepPrefab";
import LampSection from "./LampSection";
import LiveState from "./LiveState";
import LoopsSection from "./LoopsSection";
import PathSection from "./PathSection";
import Script from "./Script";
import PutBack from "./PutBack";
import SelectionActions from "./SelectionActions";
import SettingsSection from "./SettingsSection";
import Transform from "./Transform";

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
          <PutBack ids={[object.id]} send={send} />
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
  const hasRooms = useHasRooms();
  const isCreature = object.kind === "creature";
  const isModel = object.kind === "model" || isCreature;
  const isRow = object.row;
  const isPoint = object.kind === "pathPoint";
  const isActor = !isModel && !isRow && !isPoint && object.lamp === null;
  const edit = (change: Edit) => send({type: "edit", id, ...change});

  return (
    <div className="inspector">
      <Head object={object} edit={edit} send={send} />
      {object.modelProblem !== "" && <span className="note problem">{object.modelProblem}</span>}
      <HappenSection object={object} send={send} />
      {isRow && <span className="note">{object.placed ? FLOOR_MEANING : NUMBER_MEANING}</span>}
      {!isRow && <Transform object={object} isModel={isModel} edit={edit} />}
      {isModel && !object.isRoom && <UseSection use={object.use} onChange={(use) => edit({use})} />}
      {object.lamp !== null && <LampSection lamp={object.lamp} onChange={(lamp, preview) => edit({lamp, preview})} />}
      {object.flame !== null && <FlameSection flame={object.flame} onChange={(flame, preview) => edit({flame, preview})} />}
      {exit !== null && <ExitSection exit={exit} send={send} onChange={(next) => edit({exit: next})} />}
      {object.modelFiles.length > 0 && <ModelFiles files={object.modelFiles} send={send} />}
      {object.materials.length > 0 && <MaterialSection materials={object.materials} send={send} />}
      <Animations send={send} />
      {isCreature && <LoopsSection object={object} onChange={(loops) => edit({loops})} />}
      {(isActor || isCreature) && <Script object={object} send={send} />}
      {isActor && <LiveScripts send={send} />}
      {isPoint && <PathSection object={object} edit={edit} />}
      {object.sources !== null && <Connections id={id} sources={object.sources} send={send} />}
      {isActor && <SettingsSection object={object} edit={edit} send={send} />}
      {isActor && <LiveState send={send} />}
      {(isModel || isActor) && <KeepPrefab send={send} />}
      <Section title="Details">
        {isModel && <Row label="File"><span className="line-name">{object.model.split("/").pop()}</span></Row>}
        {!isModel && hasRooms && <Row label="Room"><span className="line-name">{roomTitle(stage, room)}</span></Row>}
        {isActor && (
          <Row label="Shown in">
            <span>{version === null ? "Every layer" : `Layer ${version}  ${versionTitle(stage, room, version)}`}</span>
          </Row>
        )}
      </Section>
    </div>
  );
}
