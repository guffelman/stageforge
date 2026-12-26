import type {GameOption, OptionGroup, OtherMod} from "../state/protocol";

export const SETTINGS = "settings";
export const PROJECT_PAGE = `${SETTINGS}/project`;
const MOD_PAGE = `${SETTINGS}/mod/`;

export interface OwnedOption {
  key: string;
  heading: string;
  option: GameOption;
  mod: OtherMod | null;
}

export interface SettingsPage {
  place: string;
  title: string;
  mod: OtherMod | null;
  options: OwnedOption[];
}

const own = (groups: OptionGroup[], mod: OtherMod | null): OwnedOption[] =>
  groups.flatMap(({title, options}) =>
    options.map((option) => ({
      key: `${mod?.folder ?? ""} ${option.id}`,
      heading: option.heading || title,
      option,
      mod,
    })),
  );

export const gamePages = (groups: OptionGroup[]): SettingsPage[] =>
  groups.map((group) => ({
    place: `${SETTINGS}/${group.title}`,
    title: group.title,
    mod: null,
    options: own([group], null),
  }));

export const modPages = (mods: OtherMod[]): SettingsPage[] =>
  mods.map((mod) => ({place: MOD_PAGE + mod.folder, title: mod.name, mod, options: own(mod.groups, mod)}));
