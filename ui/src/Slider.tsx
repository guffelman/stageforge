import {followPointer} from "./drag";

interface Props {
  share: number;
  width: number;
  onChange: (share: number) => void;
}

const THUMB = 10;

export default function Slider({share, width, onChange}: Props) {
  return (
    <div
      className="slider"
      style={{width}}
      onPointerDown={(event) => {
        const {left} = event.currentTarget.getBoundingClientRect();
        const from = event.clientX;
        const choose = (x: number) => onChange(Math.max(0, Math.min(1, (x - left) / width)));
        choose(from);
        followPointer(event, (dx) => choose(from + dx));
      }}
    >
      <div className="slider-line" />
      <div className="slider-thumb" style={{left: share * width - THUMB / 2}} />
    </div>
  );
}
