import {followPointer} from "./drag";

interface Props {
  share: number;
  onChange: (share: number, preview: boolean) => void;
}

export default function Slider({share, onChange}: Props) {
  const place = `${share * 100}%`;
  return (
    <div
      className="slider"
      onPointerDown={(event) => {
        const {left, width} = event.currentTarget.getBoundingClientRect();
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
      <div className="slider-fill" style={{width: place}} />
      <div className="slider-thumb" style={{left: place}} />
    </div>
  );
}
