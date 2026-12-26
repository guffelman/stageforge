import ColorField from "../controls/ColorField";
import Row from "../controls/Row";
import Section from "../controls/Section";
import Segments from "../controls/Segments";
import Slider from "../controls/Slider";
import {HERO} from "../courage";
import type {LampLook} from "../state/protocol";

interface Props {
  lamp: LampLook;
  onChange: (lamp: LampLook, preview: boolean) => void;
}

const UNITS_PER_METER = 100;
const NEAREST = 100;
const FARTHEST = 5000;
const WIDEST = 90;
const FIRST_CONE = 40;

const toShare = (reach: number) => Math.log(Math.max(reach, NEAREST) / NEAREST) / Math.log(FARTHEST / NEAREST);
const toReach = (share: number) => Math.round(NEAREST * (FARTHEST / NEAREST) ** share);

export default function LampSection({lamp, onChange}: Props) {
  const isCone = lamp.cone > 0;
  return (
    <Section title="Light">
      <ColorField label="Color" value={lamp.color} onChange={(color, preview) => onChange({...lamp, color}, preview)} />
      <Row label="Reaches">
        <div className="value">
          <Slider share={toShare(lamp.reach)} onChange={(share, preview) => onChange({...lamp, reach: toReach(share)}, preview)} />
          <span className="amount">{`${(lamp.reach / UNITS_PER_METER).toFixed(1)} m`}</span>
        </div>
      </Row>
      <Segments
        options={[{key: false, title: "All around"}, {key: true, title: "Cone"}]}
        value={isCone}
        onPick={(cone) => onChange({...lamp, cone: cone ? FIRST_CONE : 0}, false)}
      />
      {isCone && (
        <Row label="Width">
          <div className="value">
            <Slider share={lamp.cone / WIDEST} onChange={(share, preview) => onChange({...lamp, cone: Math.max(1, Math.round(share * WIDEST))}, preview)} />
            <span className="amount">{`${Math.round(lamp.cone * 2)}°`}</span>
          </div>
        </Row>
      )}
      <span className="quiet">{`The game shows the four lamps nearest to ${HERO}`}</span>
    </Section>
  );
}
