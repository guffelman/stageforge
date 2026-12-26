import NameButton from "./NameButton";
import type {Send} from "./protocol";
import Section from "./Section";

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
