import {COLORS} from "./Icon";
import KeepPrefab from "./KeepPrefab";
import KindDot from "./KindDot";
import {KIND_NAMES, KINDS} from "./kinds";
import type {ListedObject, Send} from "./protocol";
import Section from "./Section";
import SelectionActions from "./SelectionActions";
import Subject from "./Subject";

interface Props {
  objects: ListedObject[];
  send: Send;
}

export default function GroupPanel({objects, send}: Props) {
  const counts = KINDS.map((kind) => ({kind, count: objects.filter((object) => object.kind === kind).length}));
  return (
    <div className="inspector">
      <Subject icon="actor" color={COLORS.actor} title={`${objects.length} selected`} note="Move, turn and scale them together">
        <SelectionActions send={send} />
      </Subject>
      <Section title="Details">
        {counts
          .filter(({count}) => count > 0)
          .map(({kind, count}) => (
            <div key={kind} className="value">
              <KindDot kind={kind} />
              <span className="grow">{count === 1 ? KIND_NAMES[kind].one : KIND_NAMES[kind].many}</span>
              <span>{count}</span>
            </div>
          ))}
      </Section>
      <KeepPrefab send={send} />
    </div>
  );
}
