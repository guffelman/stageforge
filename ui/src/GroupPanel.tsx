import Icon, {COLORS} from "./Icon";
import {KIND_NAMES, KINDS} from "./kinds";
import type {ListedObject, Send} from "./protocol";
import Section from "./Section";

interface Props {
  objects: ListedObject[];
  send: Send;
}

export default function GroupPanel({objects, send}: Props) {
  const counts = KINDS.map((kind) => ({kind, count: objects.filter((object) => object.kind === kind).length}));
  return (
    <div className="inspector">
      <div className="subject">
        <span className="grow strong">{`${objects.length} selected`}</span>
        <button className="tool-button" onClick={() => send({type: "duplicate"})}>
          <Icon name="copy" />
        </button>
        <button className="tool-button" onClick={() => send({type: "remove"})}>
          <Icon name="remove" color={COLORS.remove} />
        </button>
      </div>
      <Section title="Details">
        {counts
          .filter(({count}) => count > 0)
          .map(({kind, count}) => (
            <div key={kind} className="pair">
              <span className="grow quiet">{count === 1 ? KIND_NAMES[kind].one : KIND_NAMES[kind].many}</span>
              <span>{count}</span>
            </div>
          ))}
      </Section>
    </div>
  );
}
