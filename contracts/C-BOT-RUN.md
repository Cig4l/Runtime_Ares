# C-BOT-RUN

`Bot → Runtime` - sortie standard du bot - v1

Ce que le bot écrit sur sa sortie standard : une ligne JSON, terminée par LF.

| Réponse | À quel message | Délai |
| --- | --- | --- |
| [Prêt](#prêt) | `GAME_START` | Délai de démarrage, fixé par le championnat |
| [Action](#action) | `TURN_STATE` | Délai de tour, fixé par le championnat |

| Règle | Détail |
| --- | --- |
| Une réponse par tour | La réponse recopie le numéro du tour reçu (`turn`). |
| Taille | Limitée, fixée par le championnat |
| Pas de réponse à temps | Le robot ne fait rien ce tour-là (`WAIT`), raison `TIMEOUT` |
| Réponse qui n'est pas du JSON valide, trop longue, ou sans `turn` | Le robot ne fait rien ce tour-là (`WAIT`), raison `INVALID_RESPONSE` |
| Réponse arrivée en retard | Jamais prise en compte |
| Bot qui se termine, plante ou dépasse sa mémoire | Le bot est arrêté et son robot ne joue plus |
| Sortie d'erreur | Ignorée |

---

## Prêt

```json
{"ready": true}
```

---

## Action

```json
{"turn": 12, "action": "MOVE", "param": 1.5708}
```

```json
{"turn": 12, "action": "ENHANCE", "param": "VISION"}
```

| Champ | Type | Req. | Description |
| --- | --- | --- | --- |
| `turn` | int | ✓ | Numéro du tour auquel le bot répond |
| `action` | enum | ✓ | Voir ci-dessous |
| `param` | float \| string | selon l'action | Voir ci-dessous |

| `action` | `param` | Effet |
| --- | --- | --- |
| `MOVE` | angle | Se déplacer dans cette direction |
| `SHOOT` | angle | Tirer dans cette direction |
| `MINE` | — | Ramasser un cristal à proximité |
| `DEPOSIT` | — | Déposer sa cargaison à sa base |
| `ENHANCE` | `"VISION"` \| `"RANGE"` | Améliorer sa vision ou sa portée de tir |
| `REPAIR` | — | Restaurer ses points de vie |
| `WAIT` | — | Ne rien faire |