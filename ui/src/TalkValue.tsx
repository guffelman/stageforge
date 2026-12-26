import {HELD_FLAGS} from "./flagUses";
import ListPicker from "./ListPicker";
import {objectTitle} from "./names";
import {awaitedSwitch} from "./settings";
import {useLatest} from "./store";
import type {ValueKind} from "./talks";
import TextField from "./TextField";
import {useItems} from "./useItems";

interface ValueProps {
  value: number;
  onChange: (value: number) => void;
}

function SwitchPicker({value, onChange}: ValueProps) {
  const {objects} = useLatest("scene");
  const options = objects.flatMap((object) => {
    const number = awaitedSwitch(object);
    return number === null ? [] : [{key: String(number), title: objectTitle(object), note: `switch ${number}`}];
  });
  if (options.length === 0) return null;
  return <ListPicker options={options} value={String(value)} empty="Pick what it opens" onPick={(key) => onChange(Number(key))} />;
}

export default function TalkValue({kind, value, onChange}: ValueProps & {kind: ValueKind}) {
  const items = useItems();
  if (kind === "story" || kind === "item") {
    const pick = (key: string) => onChange(Number(key));
    return <ListPicker options={kind === "item" ? items : HELD_FLAGS} value={String(value)} empty={`Number ${value}`} onPick={pick} />;
  }
  return (
    <>
      {kind === "switch" && <SwitchPicker value={value} onChange={onChange} />}
      <div className="talk-number">
        <TextField
          value={String(value)}
          onCommit={(text) => {
            if (/^\d{1,5}$/.test(text.trim())) onChange(Number(text));
          }}
        />
      </div>
    </>
  );
}
