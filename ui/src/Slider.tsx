import {followPointer} from "./drag";

interface Props {
  share: number;
  width: number;
  onChange: (share: number, live: boolean) => void;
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
        const shareAt = (x: number) => Math.max(0, Math.min(1, (x - left) / width));
        let latest = shareAt(from);
        onChange(latest, true);
        followPointer(
          event,
          (dx) => {
            latest = shareAt(from + dx);
            onChange(latest, true);
          },
          () => onChange(latest, false),
        );
      }}
    >
      <div className="slider-line" />
      <div className="slider-thumb" style={{left: share * width - THUMB / 2}} />
    </div>
  );
}
