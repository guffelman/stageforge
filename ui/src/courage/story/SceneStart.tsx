import Picker from "../../controls/Picker";
import {useGoTo, useLatest} from "../../state/store";
import {cutscenePlace} from "./cutscenes";

interface Props {
  value: number;
  unset: number;
  onChange: (value: number) => void;
}

export default function SceneStart({value, unset, onChange}: Props) {
  const {cutscenes} = useLatest("cutscenes");
  const {stage} = useLatest("scene");
  const goTo = useGoTo();
  const here = cutscenes.filter((scene) => scene.stage === stage);
  const own = here.find(({number}) => number === value);
  if (here.length === 0) return null;
  return (
    <>
      <Picker
        value={own?.name ?? "Pick a cutscene"}
        chosen={String(value)}
        options={[{key: String(unset), title: "None"}, ...here.map(({number, name}) => ({key: String(number), title: name}))]}
        onPick={(key) => onChange(Number(key))}
      />
      {own !== undefined && (
        <button className="link" onClick={() => goTo(cutscenePlace(own.number))}>Edit the cutscene</button>
      )}
    </>
  );
}
