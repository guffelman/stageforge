import OnOff from "../controls/OnOff";
import Picker from "../controls/Picker";
import Row from "../controls/Row";
import {MATERIAL_EFFECTS} from "../courage";
import type {Send} from "../state/protocol";
import {useLatest} from "../state/store";

interface Props {
  label: string;
  effect: string;
  onAdd: (text: string) => void;
  send: Send;
}

const EFFECTS = MATERIAL_EFFECTS.map(({title, note}) => ({key: title, title, note}));

export default function MaterialEffect({label, effect, onAdd, send}: Props) {
  const {shaders} = useLatest("files");
  const shader = shaders.find(({name}) => name === effect);
  if (shader === undefined) {
    return (
      <Row label={label}>
        <Picker
          value="No effect"
          options={EFFECTS}
          onPick={(key) => {
            const picked = MATERIAL_EFFECTS.find(({title}) => title === key);
            if (picked !== undefined) onAdd(picked.text);
          }}
        />
      </Row>
    );
  }
  return (
    <Row label={label}>
      <div className="actions">
        <OnOff on={shader.on} onChange={(on) => send({type: "turnShader", name: effect, on})} />
        <button className="link" onClick={() => send({type: "openShader", name: effect})}>
          {shader.problem === "" ? "Edit effect" : "Fix the mistake"}
        </button>
      </div>
    </Row>
  );
}
