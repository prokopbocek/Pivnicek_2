<!--
  Copyright (c) 2026 Prokop Bocek. All rights reserved.
  This file was created by Prokop Bocek.
-->

# Pivníček 2.0 – Pre-configured menu

> Moved out of `SPEC.MD` (section 3.1). Implemented by `MenuSeeder` (`src/menuseeder.{h,cpp}`).

On the first start the menu is filled with these items (price empty). They are
ordinary items: they can be edited and deleted, and they are created **only once** (deleting them does not bring them
back). The two wine items were added in Phase 4 and have their own flag (`wine_seeded`): a menu that was pre-configured before
gets them once, on the first start of the new version (Q36).

| Category | Name (Czech) | Volume | Alcohol | English name (Q3) |
|----------|-----------------------------|--------|---------|---------------------------------------|
| beer  | Pilsner Urquell Velký | 500 ml | 4,7 % | Pilsner Urquell Large |
| beer  | Pilsner Urquell Malý  | 300 ml | 4,7 % | Pilsner Urquell Small |
| drink | Zelená Velká          | 40 ml  | 19 %  | Zelená Large |
| drink | Zelená Malá           | 20 ml  | 19 %  | Zelená Small |
| drink | Rum Velký             | 40 ml  | 37,5 % | Rum Large |
| drink | Rum Malý              | 20 ml  | 37,5 % | Rum Small |
| wine  | Červené víno          | 100 ml | 13 %  | Red wine |
| wine  | Bílé víno             | 100 ml | 11 %  | White wine |
| food  | Guláš                 | –      | –     | Goulash |
| food  | Smažák                | –      | –     | Fried cheese (Smažák) |
| food  | Steak                 | –      | –     | Steak |
| food  | Salát                 | –      | –     | Salad |
| food  | Pizza                 | –      | –     | Pizza |
| food  | Hamburger             | –      | –     | Hamburger |
