import OnOff from "../controls/OnOff";
import Row from "../controls/Row";
import Segments from "../controls/Segments";
import type {BakeQuality, Send, StageLight} from "../state/protocol";
import {useLatest} from "../state/store";

interface Props {
  light: StageLight;
  send: Send;
  onChange: (light: StageLight) => void;
}

const QUALITIES: {key: BakeQuality; title: string}[] = [
  {key: "draft", title: "Draft"},
  {key: "good", title: "Good"},
  {key: "best", title: "Best"},
];

export default function BakeSettings({light, send, onChange}: Props) {
  const {probes} = useLatest("state");
  return (
    <>
      <Row label="Baked light">
        <OnOff on={light.baked} onChange={(baked) => onChange({...light, baked})} />
      </Row>
      {light.baked && (
        <>
          <Segments
            options={QUALITIES}
            value={light.bakeQuality}
            onPick={(bakeQuality) => onChange({...light, bakeQuality})}
          />
          <span className="quiet">Better light takes longer to build</span>
          <Row label="Show light points">
            <OnOff on={probes} onChange={(on) => send({type: "probes", on})} />
          </Row>
        </>
      )}
    </>
  );
}
