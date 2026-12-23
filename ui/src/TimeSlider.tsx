import Slider from "./Slider";

interface Props {
  hour: number;
  onChange: (hour: number) => void;
}

const DAY = 24;
const LAST = DAY - 1 / 60;

const pad = (value: number) => String(value).padStart(2, "0");

export default function TimeSlider({hour, onChange}: Props) {
  const minutes = Math.round(hour * 60) % (DAY * 60);

  return (
    <div className="time">
      <span className="quiet">Time</span>
      <span className="clock">{`${pad(Math.floor(minutes / 60))}:${pad(minutes % 60)}`}</span>
      <Slider share={hour / DAY} width={140} onChange={(share) => onChange(Math.min(LAST, share * DAY))} />
    </div>
  );
}
