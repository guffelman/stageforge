import ListPicker from "../../controls/ListPicker";
import type {Option} from "../../controls/Picker";
import Row from "../../controls/Row";
import ValueField from "../../controls/ValueField";
import type {OptionValue} from "../../state/protocol";
import {useLatest} from "../../state/store";
import {ACTION_OPTIONS, startValue, STORY_OPTIONS, valueKind} from "../modActions";
import {stageTitle} from "../names";
import {useSoundOptions} from "../soundEffects";
import {useItems} from "../useItems";
import {useStages} from "../useStages";
import MissionPicker from "./MissionPicker";

interface Act {
  action: string;
  value: OptionValue;
}

interface Props extends Act {
  label: string;
  nothing?: string;
  onChange: (act: Act) => void;
}

function ActionValue({action, value, onChange}: Act & {onChange: (value: OptionValue) => void}) {
  const stages = useStages();
  const {cutscenes} = useLatest("cutscenes");
  const items = useItems();
  const sounds = useSoundOptions();
  const list = (options: readonly Option[]) => (
    <ListPicker options={options} value={String(value)} empty={`Number ${value}`} onPick={(key) => onChange(Number(key))} />
  );
  switch (valueKind(action)) {
    case "item":
      return list(items);
    case "story":
      return list(STORY_OPTIONS);
    case "mission":
      return <MissionPicker value={Number(value)} onChange={onChange} />;
    case "scene":
      return list(cutscenes.map(({number, name, stage}) => ({key: String(number), title: name, note: `in ${stageTitle(stage)}`})));
    case "sound":
      return <ListPicker options={sounds} value={String(value)} empty="Pick a sound" onPick={onChange} />;
    case "stage":
      return <ListPicker options={stages} value={String(value)} empty="Pick a stage" onPick={onChange} />;
    default:
      return <ValueField value={value} onChange={onChange} />;
  }
}

export default function ActionRows({label, nothing, action, value, onChange}: Props) {
  const options = nothing === undefined ? ACTION_OPTIONS : [{key: "", title: nothing}, ...ACTION_OPTIONS];
  return (
    <>
      <Row label={label}>
        <ListPicker options={options} value={action} empty="" onPick={(name) => onChange({action: name, value: startValue(name)})} />
      </Row>
      {action !== "" && (
        <Row label="With">
          <ActionValue action={action} value={value} onChange={(next) => onChange({action, value: next})} />
        </Row>
      )}
    </>
  );
}
