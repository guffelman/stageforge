import Picker from "../controls/Picker";
import Row from "../controls/Row";
import Section from "../controls/Section";
import type {SceneObject} from "../state/protocol";
import {useLatest} from "../state/store";

interface Props {
  object: SceneObject;
  onChange: (loops: Record<string, boolean>) => void;
}

const USUAL = {key: "usual", title: "As made", note: "Loops when Blender marks it as cyclic, or when it is one like idle or walk"};
const LOOPS = {key: "loops", title: "Loops"};
const ONCE = {key: "once", title: "Plays once"};
const OPTIONS = [USUAL, LOOPS, ONCE];

function chosenFor(loops: boolean | undefined) {
  if (loops === undefined) return USUAL;
  return loops ? LOOPS : ONCE;
}

export default function LoopsSection({object: {id, loops}, onChange}: Props) {
  const {clips} = useLatest("creatures");
  const names = clips.find(({object}) => object === id)?.names ?? [];
  if (names.length === 0) return null;
  const pick = (name: string, key: string) => {
    const {[name]: _, ...others} = loops;
    onChange(key === USUAL.key ? others : {...others, [name]: key === LOOPS.key});
  };
  return (
    <Section title="Animations" count={names.length}>
      {names.map((name) => {
        const {key, title} = chosenFor(loops[name]);
        return (
          <Row key={name} label={name}>
            <Picker value={title} chosen={key} options={OPTIONS} onPick={(next) => pick(name, next)} />
          </Row>
        );
      })}
    </Section>
  );
}
