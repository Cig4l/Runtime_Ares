# C-RUN-BOT

`Runtime → Bot` - entrée standard du bot - v1

Ce que le bot lit sur son entrée standard : une ligne JSON par message, terminée par LF.

| Message | Quand |
| --- | --- |
| [`GAME_START`](#game_start) | Une fois, au démarrage |
| [`TURN_STATE`](#turn_state) | À chaque tour, tant que le robot est en jeu |

À la fin du match, le bot est arrêté : il ne reçoit aucun message de fin.

---

## GAME_START

Tout ce qui ne change pas pendant le match.

```json
{
  "type": "GAME_START",
  "robotId": "red-1",
  "seed": 6620154873,
  "mode": "COURSOCRISTO",
  "maxTurns": 300,
  "targetScore": 50,
  "arena": {
    "width": 40,
    "height": 30,
    "walls": [
      {"position": {"x": 18, "y": 10}, "width": 4, "height": 10}
    ]
  },
  "basePosition": {"x": 0, "y": 0},
  "teams": [
    {"teamId": "red", "robotIds": ["red-1", "red-2"]},
    {"teamId": "blue", "robotIds": ["blue-1", "blue-2"]}
  ],
  "parameters": {"hpMax": 100, "energyMax": 100, "moveSpeed": 1.5, "...": "..."}
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `GAME_START` |
| `robotId` | id | ✓ | Robot piloté par le bot |
| `seed` | seed | ✓ | Graine propre au bot : sa seule source d'aléa autorisée |
| `mode` | enum | ✓ | `COURSOCRISTO` \| `DEATHMATCH` |
| `maxTurns` | int | ✓ | Nombre maximal de tours |
| `targetScore` | int | | Score qui termine le match, s'il y en a un |
| `arena.width .height` | float | ✓ | Dimensions de l'arène |
| `arena.walls[]` | array | ✓ | Murs : `{position, width, height}`, `position` = coin bas-gauche |
| `basePosition` | position | ✓ | Position de la base de l'équipe du robot. |
| `teams[]` | array | ✓ | Composition des équipes : `{teamId, robotIds[]}` |
| `parameters` | object | ✓ | Valeurs de jeu du match : `clé → valeur`. Voir `S-PARAMS` |

## TURN_STATE

La situation du robot à ce tour. Elle est complète : le bot n'a besoin de rien retenir des tours précédents.

```json
{
  "type": "TURN_STATE",
  "turn": 12,
  "teamScore": 12,
  "robot": {
    "position": {"x": 12.5, "y": 8.0},
    "direction": 0.7854,
    "hp": 80,
    "energy": 40,
    "cargo": 3,
    "shootRange": 8.0,
    "visionRange": 10.0,
    "enhanced": false
  },
  "previousAction": {"action" : "REPAIR","status": "FAILURE", "reason": "NOT_ENOUGH_ENERGY"},
  "perception": {
    "allies": [
      {"robotId": "red-2", "position": {"x": 14.0, "y": 9.0}}
    ],
    "enemies": [
      {"robotId": "blue-1", "teamId": "blue", "position": {"x": 20.0, "y": 15.0}}
    ],
    "crystals": [ {"position": {"x": 20.0, "y": 10.0}} ],
    "bases": []
  }
}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `type` | string | ✓ | `TURN_STATE` |
| `turn` | int ≥ 1 | ✓ | Numéro du tour |
| `teamScore` | int | ✓ | Score de l'équipe du robot |
| `robot.position` | position | ✓ | Position du robot. Voir `Conventions` |
| `robot.direction` | angle | ✓ | Direction du robot en radians. Voir `Conventions` |
| `robot.hp` | int | ✓ | Points de vie |
| `robot.energy` | int | ✓ | Énergie |
| `robot.cargo` | int | ✓ | Cristaux transportés |
| `robot.shootRange` | float | ✓ | Portée de tir actuelle |
| `robot.visionRange` | float | ✓ | Portée de vision actuelle |
| `robot.enhanced` | bool | ✓ | `ENHANCE` déjà utilisé |
| `previousAction` | object \| null | ✓ | Issue de l'action du tour précédent. `null` au premier tour |
| `previousAction.action` | enum \| null | ✓ | Précédente action (voir `C-BOT-RUN`). Vaut `null` si inconnue. |
| `previousAction.status` | enum | ✓ | `SUCCESS` : exécutée. `FAILURE` : remplacée par `WAIT` |
| `previousAction.reason` | enum | | Si `FAILURE` : la raison, voir ci-dessous |
| `perception.allies[]` | array | ✓ | Alliés visibles : `{robotId, position}` |
| `perception.enemies[]` | array | ✓ | Ennemis visibles : `{robotId, teamId, position}` |
| `perception.crystals[]` | array | ✓ | Cristaux visibles : `{position}` |
| `perception.bases[]` | array | ✓ | Bases visibles : `{teamId, position}` |

### `previousAction.reason`

| Valeur | Actions concernées | Cas |
| --- | --- | --- |
| `TIMEOUT` | — | Pas de réponse à temps |
| `INVALID_RESPONSE` | — | Réponse qui n'est pas du JSON valide, trop longue, ou sans `turn` |
| `INVALID_ACTION` | toutes | Action inconnue, `param` manquant ou mal typé |
| `BLOCKED` | `MOVE` | Déplacement bloqué par un mur, le bord de l'arène ou un autre robot. Le robot n'a pas bougé |
| `NOT_ENOUGH_ENERGY` | toutes sauf `WAIT` | Énergie insuffisante pour l'action |
| `CARGO_FULL` | `MINE` | Cargaison pleine |
| `NO_CRYSTAL_IN_RANGE` | `MINE` | Aucun cristal à proximité |
| `CARGO_EMPTY` | `DEPOSIT` | Rien à déposer |
| `BASE_OUT_OF_RANGE` | `DEPOSIT`, `ENHANCE` | Robot à plus de `interactRange` de sa base |
| `ALREADY_ENHANCED` | `ENHANCE` | Amélioration déjà utilisée |
| `NOT_ENOUGH_POINTS` | `ENHANCE` | Score de l'équipe insuffisant pour payer l'amélioration |
| `HP_FULL` | `REPAIR` | Points de vie déjà au maximum |