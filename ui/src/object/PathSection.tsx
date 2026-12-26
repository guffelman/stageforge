import Row from "../controls/Row";
import Section from "../controls/Section";
import TextField from "../controls/TextField";
import type {Edit, SceneObject} from "../state/protocol";

const VALUES = 4;
const HIGHEST = 255;

function routeOf(path: SceneObject["path"]) {
  if (path === null) return "No path uses this point";
  return path.closed ? "Goes round and round" : "Goes from the first point to the last";
}

export default function PathSection({object, edit}: {object: SceneObject; edit: (change: Edit) => void}) {
  const {path, params} = object;
  const change = (index: number, text: string) => {
    if (!/^\d+$/.test(text.trim())) return;
    const digits = Math.min(Number(text), HIGHEST).toString(16).padStart(2, "0");
    edit({params: params.slice(0, index * 2) + digits + params.slice(index * 2 + 2)});
  };

  return (
    <Section title="Path">
      <span className="quiet">{routeOf(path)}</span>
      {Array.from({length: VALUES}, (_, index) => (
        <Row key={index} label={`Value ${index + 1}`}>
          <TextField value={String(parseInt(params.slice(index * 2, index * 2 + 2), 16))} onCommit={(text) => change(index, text)} />
        </Row>
      ))}
    </Section>
  );
}
