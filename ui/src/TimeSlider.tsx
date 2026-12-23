import {followPointer} from "./drag";

interface Props {
  hour: number;
  right: number;
  onChange: (hour: number) => void;
}

const WIDTH = 140;
const DAY = 24;
const LAST = DAY - 1 / 60;

const pad = (value: number) => String(value).padStart(2, "0");

export default function TimeSlider({hour, right, onChange}: Props) {
  const minutes = Math.round(hour * 60) % (DAY * 60);
  const left = right - WIDTH;
  const choose = (x: number) => onChange(Math.max(0, Math.min(LAST, ((x - left) / WIDTH) * DAY)));

  return (
    <div className="time">
      <span className="quiet">Time</span>
      <span className="clock">{`${pad(Math.floor(minutes / 60))}:${pad(minutes % 60)}`}</span>
      <div
        className="time-track"
        style={{width: WIDTH}}
        onPointerDown={(event) => {
          const from = event.clientX;
          choose(from);
          followPointer(event, (dx) => choose(from + dx));
        }}
      >
        <div className="time-line" />
        <div className="time-thumb" style={{left: (hour / DAY) * WIDTH - 5}} />
      </div>
    </div>
  );
}
