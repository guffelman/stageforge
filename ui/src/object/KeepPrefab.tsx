import NameButton from "../controls/NameButton";
import Section from "../controls/Section";
import type {Send} from "../state/protocol";

export default function KeepPrefab({send}: {send: Send}) {
  return (
    <Section title="Prefab">
      <NameButton
        icon="copy"
        title="Save to use again"
        hint="Name of the prefab"
        onName={(title) => send({type: "keepPrefab", title})}
      />
    </Section>
  );
}
