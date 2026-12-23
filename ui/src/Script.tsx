import Icon, {COLORS} from "./Icon";
import type {SceneObject, Send} from "./protocol";
import Section from "./Section";

const STAGE = "stage";

export default function Script({object, scripts, send}: {object: SceneObject; scripts: string[]; send: Send}) {
  const {script} = object;
  const others = scripts.filter((name) => name !== STAGE && name !== script);

  return (
    <Section title="Script">
      {script !== "" && (
        <div className="pair">
          <span className="line-name">{`${script}.luau`}</span>
          <div className="grow" />
          <button className="action" onClick={() => send({type: "openScript", name: script})}>
            <Icon name="edit" />
            <span>Edit</span>
          </button>
          <button className="tool-button" onClick={() => send({type: "setScript", name: ""})}>
            <Icon name="remove" color={COLORS.remove} />
          </button>
        </div>
      )}
      <div className="actions">
        {script === "" && (
          <button className="action primary" onClick={() => send({type: "newScript"})}>
            <Icon name="script" color={COLORS.white} />
            <span>New script</span>
          </button>
        )}
        {others.map((name) => (
          <button key={name} className="action" onClick={() => send({type: "setScript", name})}>
            {`Use ${name}`}
          </button>
        ))}
      </div>
    </Section>
  );
}
