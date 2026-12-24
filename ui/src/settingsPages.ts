export const SETTINGS = "settings";
export const ALL_SETTINGS = "All";

export const pageOf = (title: string) => (title === ALL_SETTINGS ? SETTINGS : `${SETTINGS}/${title}`);

export const PROJECT_PAGE = `${SETTINGS}/project`;
