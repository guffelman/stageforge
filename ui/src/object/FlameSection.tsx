import Row from "../controls/Row";
import Section from "../controls/Section";
import Slider from "../controls/Slider";
import type {FlameLook} from "../state/protocol";

interface Props {
  flame: FlameLook;
  onChange: (flame: FlameLook, preview: boolean) => void;
}

const SMALLEST = 0.25;
const BIGGEST = 3;
const ROWS: {key: keyof FlameLook; title: string}[] = [
  {key: "size", title: "Size"},
  {key: "height", title: "Height"},
];

const toShare = (value: number) => (value - SMALLEST) / (BIGGEST - SMALLEST);
const toValue = (share: number) => Math.round((SMALLEST + share * (BIGGEST - SMALLEST)) * 20) / 20;

export default function FlameSection({flame, onChange}: Props) {
  return (
    <Section title="Flame">
      {ROWS.map(({key, title}) => (
        <Row key={key} label={title}>
          <div className="value">
            <Slider share={toShare(flame[key])} onChange={(share, preview) => onChange({...flame, [key]: toValue(share)}, preview)} />
            <span className="amount">{`${Math.round(flame[key] * 100)}%`}</span>
          </div>
        </Row>
      ))}
    </Section>
  );
}
