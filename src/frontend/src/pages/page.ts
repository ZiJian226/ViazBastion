export interface RouteParams {
  pathname: string;
  slug?: string;
}

export interface PageModule {
  render(params: RouteParams): HTMLElement;
  mount?(root: HTMLElement, params: RouteParams): Promise<void>;
}
