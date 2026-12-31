import {COURAGE, GUIDE_PAGES} from "../courage";
import type {IconName} from "../controls/Icon";
import type {PlaceWord} from "../stage/placeWord";

export interface Page {
  title: string;
  icon: IconName;
  place?: string;
  text: string;
  steps: string[];
}

export const KEYS: Page = {title: "Keys", icon: "settings", text: "", steps: []};

function commonPages({one, a, many}: PlaceWord, hasMap: boolean): Page[] {
  const pages: (Page | false)[] = [
    {
      title: "First steps",
      icon: "project",
      place: "overview",
      text: "A project holds everything you change.",
      steps: [
        `Click the name at the top to open ${a} of the game.`,
        "Fly with W A S D while you hold the right mouse button.",
        "Click something in the view to select it.",
        "Save keeps your changes in the project. The game itself stays as it is.",
      ],
    },
    {
      title: "Find your way around",
      icon: "search",
      place: "overview",
      text: "The icons on the left switch between workspaces. Each one keeps the panels for one kind of work.",
      steps: [
        `Search finds ${many}, objects and panels by their name.`,
        "Drag a tab to move its panel. Close it with the cross, and add another one with the plus.",
        "Layout at the bottom left saves how you arranged things under a name. Standard is always there to go back to.",
        "Problems opens from the bar at the bottom.",
      ],
    },
    {
      title: "Move and arrange",
      icon: "move",
      place: "inspector",
      text: "Click something in the view to select it.",
      steps: [
        "1, 2 and 3 switch between moving, turning and scaling.",
        "G drops the selection to the ground.",
        "F takes you to the selected object.",
        "The Inspector on the right holds every setting of the object.",
      ],
    },
    hasMap && {
      title: "The map",
      icon: "map",
      place: "map",
      text: `The Map tab shows the whole ${one} from above.`,
      steps: [
        "Click anywhere on it to go there.",
        "Zoom with the wheel, or with plus and minus.",
        "Click the name of an area to go to it. The buttons at the side show the borders.",
        "The arrows at the top take you back to where you were.",
      ],
    },
    {
      title: "Your changes",
      icon: "check",
      place: "changes",
      text: "The project keeps only what is different from the game.",
      steps: [
        "The Changes tab lists everything you changed, added and removed.",
        "Put back returns one thing to how it is in the game, or everything at once.",
        "Versions keeps earlier states of the project.",
      ],
    },
  ];
  return pages.filter((page) => page !== false);
}

export function pagesFor(framework: string, word: PlaceWord, hasMap: boolean): Page[] {
  return [...(framework === COURAGE ? (GUIDE_PAGES as Page[]) : commonPages(word, hasMap)), KEYS];
}
