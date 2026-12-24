import Animations from "./Animations";
import ExitSection from "./ExitSection";
import {groupOf, GROUPS} from "./groups";
import {KIND_NAMES} from "./kinds";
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
      </div>
    </>
  );
}

const FLOOR_MEANING = "The ground itself leads here. Changing it moves every piece of ground that uses this exit";
const NUMBER_MEANING = "People, events and the story use this exit by its number. Boxes and doors keep their own";

export default function Inspector({object, send}: {object: SceneObject; send: Send}) {
  const {stage} = useLatest("scene");
  const {id, room, exit, layer: version} = object;
  const isModel = object.kind === "model";
  const isRow = object.row;
  const isPoint = object.kind === "pathPoint";
  const isActor = !isModel && !isRow && !isPoint;
  const edit = (change: Edit) => send({type: "edit", id, ...change});

  return (
    <div className="inspector">
      <Head object={object} edit={edit} send={send} />
      {isRow && <span className="note">{object.placed ? FLOOR_MEANING : NUMBER_MEANING}</span>}
      {!isRow && <Transform object={object} isModel={isModel} edit={edit} />}
      {isModel && <UseSection use={object.use} onChange={(use) => edit({use})} />}
      {exit !== null && <ExitSection exit={exit} send={send} onChange={(next) => edit({exit: next})} />}
      {object.modelFiles.length > 0 && <ModelFiles files={object.modelFiles} send={send} />}
      <Animations send={send} />
      {isActor && <Script object={object} send={send} />}
      {isPoint && <PathSection object={object} edit={edit} />}
      {isActor && <SettingsSection object={object} edit={edit} send={send} />}
      {isActor && <LiveState send={send} />}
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
