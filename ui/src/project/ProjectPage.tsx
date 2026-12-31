import Icon, {COLORS} from "../controls/Icon";
import Row from "../controls/Row";
import TextField from "../controls/TextField";
import {stageTitle} from "../courage";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";
import OtherMods from "./OtherMods";
import {usePlaceWord} from "../stage/placeWord";

const FIELDS = [
  {key: "name", label: "Name"},
  {key: "author", label: "Author"},
  {key: "version", label: "Version"},
] as const;

export default function ProjectPage({height, send}: {height: number; send: Send}) {
  const word = usePlaceWord();
  const project = useLatest("project");
  const {id, folder, stages} = project;
  return (
    <div className="project-page" style={{height}}>
      <div className="project-form">
        <span className="form-title">Project</span>
        {FIELDS.map(({key, label}) => (
          <Row key={key} label={label}>
            <TextField value={project[key]} onCommit={(value) => send({type: "editProject", [key]: value})} />
          </Row>
        ))}
        <Row label="Folder">
          <span className="quiet path">{folder}</span>
          <button className="link" onClick={() => send({type: "showProject"})}>Show the folder</button>
        </Row>
      </div>
      <div className="project-column">
        <OtherMods send={send} />
        <div className="project-form">
          <span className="form-title">{`${word.Many} in the mod (${stages.length})`}</span>
          <span className="quiet">
            {stages.length === 0 ? `Every ${word.one} you save goes into one mod` : `The mod is called ${id}`}
          </span>
          {stages.length > 0 && (
            <div className="well">
              {stages.map((stage) => (
                <div key={stage} className="project-stage">
                  <Icon name="stage" size={13} color={COLORS.stage} />
                  <span className="line-name">{stageTitle(stage)}</span>
                  {stageTitle(stage) !== stage && <span className="code">{stage}</span>}
                </div>
              ))}
            </div>
          )}
        </div>
      </div>
    </div>
  );
}
