const PATHS = {
  move: "M8 1v14M1 8h14M8 1l-2 2.5M8 1l2 2.5M8 15l-2-2.5M8 15l2-2.5M1 8l2.5-2M1 8l2.5 2M15 8l-2.5-2M15 8l-2.5 2",
  turn: "M13.5 8a5.5 5.5 0 1 1-1.8-4.1M13.5 1.5v3.4h-3.4",
  scale: "M2 14V9M2 14h5M2 14L14 2M14 2v5M14 2H9",
  magnet: "M3 2v6a5 5 0 0 0 10 0V2h-3v6a2 2 0 0 1-4 0V2zM3 5h3M10 5h3",
  drop: "M8 1.5v8M8 9.5l-3-3M8 9.5l3-3M2 13.5h12",
  edit: "M11 2.5l2.5 2.5-8 8H3v-2.5z",
  script: "M5.5 4.5L2 8l3.5 3.5M10.5 4.5L14 8l-3.5 3.5",
  undo: "M3 6h7a3.5 3.5 0 0 1 0 7H6M3 6l3-3M3 6l3 3",
  redo: "M13 6H6a3.5 3.5 0 0 0 0 7h4M13 6l-3-3M13 6l-3 3",
  save: "M2.5 2.5h9l2 2v9h-11zM5 2.5v4h5v-4M5 13.5v-4h6v4",
  play: "M4.5 2.5l8.5 5.5-8.5 5.5z",
  stop: "M3.5 3.5h9v9h-9z",
  open: "M5 3.5l5 4.5-5 4.5",
  back: "M10 3.5l-5 4.5 5 4.5",
  closed: "M3.5 5.5l4.5 5 4.5-5",
  stage: "M1.5 12.5l4.5-8 3 5 1.5-2.5 4 5.5z",
  actor: "M8 1.5l5.5 3v7L8 14.5l-5.5-3v-7zM2.5 4.5L8 7.5l5.5-3M8 7.5v7",
  copy: "M5.5 5.5h8v8h-8zM3 10.5h-.5v-8h8V3",
  remove: "M3 4.5h10M6 4.5v-2h4v2M4.5 4.5l.5 9h6l.5-9",
  solid: "M8 1.5l5.5 3v7L8 14.5l-5.5-3v-7zM2.5 4.5L8 7.5l5.5-3M8 7.5v7M2.5 8L8 11l5.5-3",
  exit: "M9.5 2.5h-7v11h7M6 8h8M11.5 5.5L14 8l-2.5 2.5",
  arrival: "M8 1.5a4 4 0 0 1 4 4c0 3-4 6-4 6s-4-3-4-6a4 4 0 0 1 4-4M4.5 14.5h7",
  add: "M8 3v10M3 8h10",
  water: "M1.5 5.5c2-2 4.5-2 6.5 0s4.5 2 6.5 0M1.5 10.5c2-2 4.5-2 6.5 0s4.5 2 6.5 0",
  light: "M8 5a3 3 0 1 1 0 6 3 3 0 0 1 0-6M8 1v1.5M8 13.5V15M1 8h1.5M13.5 8H15M3 3l1 1M12 12l1 1M13 3l-1 1M4 12l-1 1",
  weather: "M4.5 9.5a2.5 2.5 0 0 1 0-5 3.5 3.5 0 0 1 6.7 0 2.5 2.5 0 0 1 .3 5zM5 12l-.7 2M8 12l-.7 2M11 12l-.7 2",
  piece: "M2.5 14v-6L8 3l5.5 5v6zM6.5 14v-4h3v4",
  search: "M7 2.5a4.5 4.5 0 1 1 0 9 4.5 4.5 0 0 1 0-9M10.3 10.3l3.5 3.5",
} as const;

export type IconName = keyof typeof PATHS;

export const COLORS = {
  text: "#c9ccd1",
  quiet: "#8b9099",
  white: "#ffffff",
  stage: "#8fb573",
  actor: "#4cc0c6",
  remove: "#e0706c",
  exit: "#f261cc",
  arrival: "#4dd966",
  chest: "#f2b833",
  door: "#5c8ffa",
  area: "#b875f2",
  water: "#5fb4e0",
  light: "#f4d35e",
};

export default function Icon({name, size = 14, color = COLORS.text}: {name: IconName; size?: number; color?: string}) {
  return (
    <svg className="icon" width={size} height={size} viewBox="0 0 16 16" fill="none">
      <path d={PATHS[name]} stroke={color} strokeWidth={1.4} strokeLinecap="round" strokeLinejoin="round" fill="none" />
    </svg>
  );
}
