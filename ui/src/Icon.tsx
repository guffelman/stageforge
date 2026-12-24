const PATHS = {
  move: "M8 1v14M1 8h14M8 1l-2 2.5M8 1l2 2.5M8 15l-2-2.5M8 15l2-2.5M1 8l2.5-2M1 8l2.5 2M15 8l-2.5-2M15 8l-2.5 2",
  turn: "M13.5 8a5.5 5.5 0 1 1-1.8-4.1M13.5 1.5v3.4h-3.4",
  scale: "M2 14V9M2 14h5M2 14L14 2M14 2v5M14 2H9",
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
  up: "M8 13V3M4 7l4-4 4 4",
  water: "M1.5 5.5c2-2 4.5-2 6.5 0s4.5 2 6.5 0M1.5 10.5c2-2 4.5-2 6.5 0s4.5 2 6.5 0",
  light: "M8 5a3 3 0 1 1 0 6 3 3 0 0 1 0-6M8 1v1.5M8 13.5V15M1 8h1.5M13.5 8H15M3 3l1 1M12 12l1 1M13 3l-1 1M4 12l-1 1",
  weather: "M4.5 9.5a2.5 2.5 0 0 1 0-5 3.5 3.5 0 0 1 6.7 0 2.5 2.5 0 0 1 .3 5zM5 12l-.7 2M8 12l-.7 2M11 12l-.7 2",
  piece: "M2.5 14v-6L8 3l5.5 5v6zM6.5 14v-4h3v4",
  picture: "M2 3h12v10H2zM2 11l4-4 3 3 2-2 3 3M10.5 5.5h.5",
  folder: "M1.5 13V3.5h4.5l1.5 2h7V13z",
  project: "M8 1.5l1.9 4.1 4.4.5-3.3 3 .9 4.4L8 11.3l-3.9 2.2.9-4.4-3.3-3 4.4-.5z",
  game: "M8 2l3.2 5.8H4.8zM4.6 8.2L7.8 14H1.4zM11.4 8.2l3.2 5.8H8.2z",
  person: "M8 2a2.7 2.7 0 1 1 0 5.4A2.7 2.7 0 0 1 8 2M2.8 14c.4-3 2.4-4.6 5.2-4.6s4.8 1.6 5.2 4.6",
  enemy: "M3 9.5V7a5 5 0 0 1 10 0v2.5l-1.5 1.2V13.5h-7v-2.8zM6 7.5v.5M10 7.5v.5M7 13.5V12M9 13.5V12",
  animal: "M8 8c2 0 3.5 2 3.5 3.7S9.8 13.5 8 13.5 4.5 13.4 4.5 11.7 6 8 8 8M3 6.5v.5M6 3v1M10 3v1M13 6.5v.5",
  item: "M8 1.5l4.5 6.5L8 14.5 3.5 8zM3.5 8h9",
  chest: "M2 13V6.5C2 4.5 3.3 3.5 5 3.5h6c1.7 0 3 1 3 3V13zM2 8h12M8 7v2.5",
  door: "M4 14V2h8v12M2.5 14h11M10 8v.5",
  switch: "M2 13h12M4 13v-2.5h8V13M6 10.5V6.5h4v4",
  area: "M2 5V2h3M11 2h3v3M14 11v3h-3M5 14H2v-3M6.5 8h3M8 6.5v3",
  path: "M3 13a1 1 0 1 0 0-.01M13 3a1 1 0 1 0 0-.01M4 12.5C10 12 5 5 12 3.5",
  filter: "M2 3h12L9.5 8.5V13l-3-1.5v-3z",
  close: "M3.5 3.5l9 9M12.5 3.5l-9 9",
  motion: "M2 13C4 13 4.5 3 8 3s4 10 6 10",
  sound: "M6 12.5a2 2 0 1 1-4 0 2 2 0 0 1 4 0M14 11a2 2 0 1 1-4 0 2 2 0 0 1 4 0M6 12.5V4l8-1.5V11",
  scene: "M2 3h4v3H2zM8 9h6v3H8zM4 6v4.5h4M8 4.5h6",
  inspector: "M2 4h6M12 4h2M2 12h2M8 12h6M10 2v4M6 10v4",
  assets: "M2 2h5v5H2zM9 2h5v5H9zM2 9h5v5H2zM9 9h5v5H9z",
  story: "M3.5 14V2M3.5 3h9l-2.5 3 2.5 3h-9",
  settings: "M8 5.5a2.5 2.5 0 1 1 0 5 2.5 2.5 0 0 1 0-5M8 1.5v2M8 12.5v2M1.5 8h2M12.5 8h2M3.4 3.4l1.4 1.4M11.2 11.2l1.4 1.4M12.6 3.4l-1.4 1.4M4.8 11.2l-1.4 1.4",
  console: "M1.5 3h13v10h-13zM4 6l2.5 2L4 10M8 10.5h3.5",
  check: "M3 8.5l3.5 3.5L13 4.5",
  warning: "M8 2l6.5 11.5h-13zM8 6.5v3.5M8 11.7v.1",
  search: "M7 2.5a4.5 4.5 0 1 1 0 9 4.5 4.5 0 0 1 0-9M10.3 10.3l3.5 3.5",
} as const;

export type IconName = keyof typeof PATHS;

export const COLORS = {
  path: "#fa9e40",
  text: "#c9ccd1",
  quiet: "#9ba2ad",
  faint: "#8a92a0",
  white: "#ffffff",
  stage: "#8fb573",
  actor: "#2ec7cc",
  remove: "#e0706c",
  exit: "#f261cc",
  arrival: "#4dd966",
  chest: "#f2b833",
  door: "#5c8ffa",
  area: "#b875f2",
  water: "#5fb4e0",
  light: "#f4d35e",
};

export const tint = (color: string) => `${color}1c`;

export default function Icon({name, size = 14, color = COLORS.text}: {name: IconName; size?: number; color?: string}) {
  return (
    <svg className="icon" width={size} height={size} viewBox="0 0 16 16" fill="none">
      <path d={PATHS[name]} stroke={color} strokeWidth={1.4} strokeLinecap="round" strokeLinejoin="round" fill="none" />
    </svg>
  );
}
