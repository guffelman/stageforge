import ListPicker from "../../controls/ListPicker";
import {useLatest} from "../../state/store";
import {stepOptions} from "./missions";

interface Props {
  value: number;
  onChange: (value: number) => void;
}

export default function MissionPicker({value, onChange}: Props) {
  const {missions} = useLatest("missions");
  const options = missions.map(({number, name}) => ({key: String(number), title: name}));
  return <ListPicker options={options} value={String(value)} empty="Pick a mission" onPick={(key) => onChange(Number(key))} />;
}

export function MissionAt({value, step, onChange}: {value: number; step: number; onChange: (value: number, step: number) => void}) {
  const {missions} = useLatest("missions");
  const options = stepOptions(missions.find(({number}) => number === value));
  return (
    <>
      <MissionPicker value={value} onChange={(next) => onChange(next, step)} />
      <ListPicker options={options} value={String(step)} empty={`Step ${step} is gone`} onPick={(key) => onChange(value, Number(key))} />
    </>
  );
}
