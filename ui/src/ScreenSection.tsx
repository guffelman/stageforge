import type {ScreenLook} from "./protocol";
import Row from "./Row";
import Section from "./Section";
import Slider from "./Slider";

interface Props {
  screen: ScreenLook;
  onChange: (screen: ScreenLook, preview: boolean) => void;
}

const ROWS: [keyof ScreenLook, string][] = [
  ["glow", "Glow"],
  ["contrast", "Contrast"],
  ["color", "Color"],
  ["warmth", "Warmth"],
  ["edges", "Shaded edges"],
  ["haze", "Haze"],
  ["focus", "Far blur"],
  ["corners", "Dark corners"],
  ["grain", "Film grain"],
];

export default function ScreenSection({screen, onChange}: Props) {
  return (
    <Section title="Screen">
      {ROWS.map(([key, title]) => (
        <Row key={key} label={title}>
          <div className="value">
            <Slider share={screen[key]} onChange={(share, preview) => onChange({...screen, [key]: share}, preview)} />
            <span className="amount">{`${Math.round(screen[key] * 100)}%`}</span>
          </div>
        </Row>
      ))}
      <span className="quiet">Seen in the game</span>
    </Section>
  );
}
