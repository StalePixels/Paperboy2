# The map of the original

Where each thing is in the player's disk image, how to decode it, and the rules of the game. Addresses are those of the running original, in hexadecimal with `0x`. `tools/map/map.json` has every item as offset and length, and `tools/map/check.py` decodes them all.

## The disk

The image is a DSK of 40 tracks. Track 0 has the protected loader. Tracks 1 to 9 each have one sector that says it is 8192 bytes long. Only its first 6144 bytes are data: the rest is the gap of the track and the start of the same sector again. The data of track `t` is at file offset `5888 + (t - 1) * 8448`. Tracks 10 to 39 are filler.

The nine pieces in a row, called *joined* here, are plain. Nothing is packed and nothing has a key.

| Joined | Address | What |
|---|---|---|
| `0x0000`-`0x1AFF` | the screen | loading screen |
| `0x1B00`-`0xB7FF` | `0x6300`-`0xFFFF` | the game |
| `0xB800`-`0xD2FF` | `0x4000`-`0x5AFF` | the panel, with the publisher's picture in the window |
| `0xD300`-`0xD7FF` | | filler |

The game starts at 0xEE00 on a 48K machine and never loads again. It uses the font of the ROM at 0x3C00. 0x5B00-0x62FF has no data on the disk: the game keeps its state there.

## Graphics

| What | Address | Format |
|---|---|---|
| map tiles | `0x6300 + 32 * n`, 256 | 16x16, two bytes a row, plain |
| their colours | `0x8400 + 4 * n` | attributes of the four cells |
| sprites | `0x8800 + 72 * n`, 53 | 24x24, three bytes a row, plain |
| their colours | `0x9800 + 9 * n` | attributes. 0 keeps what is behind. Paper 0 keeps the paper behind |
| girl's sprites | `0xEEC8`, 10 of 72 bytes | take the place of sprites 0 to 9 |
| girl's portrait | `0xF1B5`, 48 rows of 6 bytes | goes over the portrait, at column 1, line 56. Colours at `0xF2D5`, 6 rows of 6 |
| panel pieces | `0xC300 + 32 * n` | 16x16. Colours `0xC500 + 4 * n`. 0 is newspaper print, 7 a paper, 8 an empty place |
| newspaper title | `0xC151`, 19 rows of 17 bytes | at column 11, line 64 |
| small font | `0xBB00 + 8 * n`, n below 32 | 8x8: letters of the street map and other signs |

Codes from 0x20 use the ROM's font, each row ORed with itself moved one pixel to the left. The large letters are the same, with every row twice.

A sprite's mask comes from its own bytes. The table at 0xBA00 gives, for each byte of a sprite, the bits of the background that stay: those left of the first set bit less a margin, and right of the last.

The table at 0x8300 mirrors a byte. On the way back the original mirrors all tiles in place, and changes the left and right attribute of each. A mirrored sprite is read through the table.

## Texts

The printer at 0xB880 takes the text in HL, the row in D, the column in E and the colour in C. A code draws a character and goes right, or it is a command:

| Code | Effect |
|---|---|
| `0x00`-`0x5A` | the character |
| `0x5B`-`0x8B` | row += code - 0x73 |
| `0x8C`-`0xCC` | column += code - 0xAC |
| `0xCD`-`0xE5`, character | the character code - 0xCD times, downwards |
| `0xE6`-`0xEC` | colour = code - 0xA5, which is bright ink 1 to 7 |
| `0xED`-`0xF3` | colour = code - 0xEC, which is ink 1 to 7 |
| `0xF4`, n | start of a loop: n times in all |
| `0xF5` | end of the loop |
| `0xF6`, word | the printer changes the instruction at 0xE3C6. Not used |
| `0xF7`, address | go on at the address |
| `0xF8`, colour | colour |
| `0xF9`, w, h, characters | a block of w by h characters |
| `0xFA`, n, character | the character n times |
| `0xFF` | end |

A space, 0x20, moves right and draws nothing, also not its colour.

| Text | Address |
|---|---|
| boy or girl | `0xEE83`, large, at row 10, column 11 |
| menu | `0xBD46`, at row 8, column 9 |
| names of the 4 streets, large | table `0xB9D3` |
| names of the days | table `0xBCE6` |
| street map, out | `0xBC2E` at 21,12. Houses `0xBC59` at 13,10. Subscriber `0xBC4D`, other `0xBC53`, from 13,14 |
| street map, back | `0xBC7B` at 21,17. Houses `0xBC64` at 13,27. Subscriber `0xBC6F`, other `0xBC75`, from 13,25 |
| headlines, large | tables `0xBEF6`, 8 at random, and `0xBF06`, by event 1 to 4 |
| finish, start, large | `0xB9DB`, `0xB9EB` at 9,13 |
| bonus | `0xDAFC` at 14,9, large |
| all lost | `0x9C60` at 12,11, large, then `0x9C91` at 21,14 |
| clear run | `0x9CA1` at 13,14, large, then `0x9CDC` at 20,15 |
| won and lost | `0x9CC6` at 13,10, large |
| abort, cheat on, cheat off, large | `0xC7B7` at 13,13, `0xC7C6` and `0xC7D9` at 9,12 |
| key names and prompts | `0xBCFA` at 9,13, `0xEA2A` for the codes below 4 |
| score frame | `0xBCF4` at 5,1. Heart: character 0x13, colour 0x42, from row 5, column 1 |

## The window and the coordinates

The play window is 22 by 16 characters, at column 9, row 7. The world has units of 8 pixels. The map is 32 tiles wide and 128 high, and wraps from side to side. So x is 0 to 63 and y is 0 to 255. The rider starts at the largest y and rides to 0.

With the rider at (px, py), the window shows the map from column px, row py, in units. The rider is at column 8, row 12 of the window. An object at (x, y) is at column x - px + 8, row y - py + 12, all modulo 64 for the column. It shows from column -2 to 21 and row -2 to 15. On the way back, an object's x is first changed to -x - 17.

## The map of a street

Two words give the look of a week: the seed of the random numbers is the word at 0x5E50 when a street is made, and the way back adds 0x0101 to it. After the street, the old seed comes back.

1. Every row of the map is the same ground row, moved right by one tile from the row above. The ground is at 0xB840 for the street and 0xB860 for the training course. On the way back it is mirrored: tile `i` of row `r` is at column `-(i + r)`.
2. Blocks go in from row 8 down. A block has: width, height, column offset, mailbox column, mailbox row, then the tiles row by row. It goes at row `r`, column `r + offset`. The next row is `r + height + 4`. It ends when that is 0x78 or more. On the way back the columns go left from the negative of the column.
3. The block is a random number from 0 to 9 that is not the last one. A number above 9 is thrown away. The table is at 0xD82D, 4 bytes each: the block, and its list of objects or 0. On the training course it is 0 or 1 from the table at 0xD825.
4. The list of objects has entries of row offset, template address, column offset. 0x80 and a day stop the list when today is before that day. 0xFF ends it. An object's y is `2 * r - 12 + row offset`, its x is `2 * c + column offset - 8`. It starts when the rider's y is less than its y + 20.
5. On Monday, each house with a mailbox takes a random number: 175 or more is a non-subscriber (1), less is a subscriber (0). The address of the mailbox tile and that flag are the list of the leg. On the other days the number is taken and not used.

**The training course** then gets obstacles, by the same seed. From row 4, column 0, for 24 rows that are 4 apart and each one tile further on: at every other tile of the 32, a number below `0x50 + 8 * day` puts something on a tile that has 0x0B at itself, right, below, and right of below. A second number chooses: below 60 a tree, 0xF7 with 0xF8 below; below 125 a target, 0x0D; else a cone, 0x0C with 0xF2 at its right, and then the next tile is left out. When one of the four tiles is not 0x0B, the original goes on from that tile, not from the first, so obstacles can slip into the row below.

## The order of a pass

The original has no clock. A pass takes as long as its work, about 3 frames of 1/50 second. In a pass:

1. New objects start, on the street only.
2. Fire: throws a paper.
3. The steering gives the rider's picture.
4. The six map tiles under the rider are read.
5. The rider moves.
6. The kerb: the middle tile is 0x01, and the steering is 2 or more on the way out or less than 5 on the way back. He crashes.
7. Ramps start a jump.
8. The end of the course is looked for.
9. The window and the objects are drawn, and the objects move and hit.
10. A hit makes the rider crash.
11. The rider is drawn over everything.
12. Banner of the course, pause, a random number (kept at 0x5E7A), the pass counter, the eyes of the portrait, cheat, score, papers.

## The rider

Steering `s` is 0 to 6. 1 is straight on the way out, 5 on the way back. Left takes 1, else right adds 1, with the ends 0 and 6. With neither, it goes one step back to straight. Left is looked at first.

With accelerate held he moves on every pass. Without it, brake held moves on 1 pass of 4, and nothing held on 1 of 2. During a jump the steering is set to straight and he moves on every pass in which the same rule allows it.

| s | y | x |
|---|---|---|
| 0 | -1 on every other move | -1 |
| 1 | -1 | -1 |
| 2 | -1 | -1 on every other move |
| 3 | -1 | 0 |
| 4 | -1 | +1 on every other move |
| 5 | -1 | +1 |
| 6 | -1 on every other move | +1 |

If he does not jump and the middle tile under him is 0x2F or more before the move, he crashes and does not move. On the course each move is worth 1 point.

The tiles under him are at map row `((y - 1) >> 1) + 6` and column `((x - 1) >> 1) + 4`: three there and three in the row below. The middle one is the second of the lower row.

**Picture:** the table at 0xEC8D has, for each s, the first of two sprites and a mirror mark. The pass counter's bit 0 chooses. In a jump it is sprite 8.

**Jump:** a tile of 0x0E, 0x0F, 0x17, 0x1B, 0x1C or 0x1F in one of the three places of the lower row starts a jump of 9 passes, and 5 points. The table at 0xA17A has the height in pixels for each remaining pass. In a jump the tiles do nothing.

**Start and speed of a leg:** out from (0x0C, 0xF0), the word at 0x9ABF; back from the word at 0x9AF3.

**Crash:** the crash sprite 9 shows, except after types 14 and 3. Four notes from 0xEDBF, a wait, then one life less. With no life left the game ends. On the course a crash ends the course. Then he goes back to the middle of the pavement: y less 1 to 7, down to 0 at most, and x moves by 1 a time until (y + x) & 63, or (x - y - 1) & 63 on the way out, is 0x13 out or 0x1B back. He blinks for 12 passes, in which nothing hits him.

**The end of a leg:** y = 0. Out goes to back, and back to the course. The course ends at y = 0 or when the second tile of both rows is 0x22.

## Papers thrown

12 papers at the start of each street. Fire throws one when a place is free, once for each press. It starts at window position (10, 20), moves by the script of its template, 0xE8B6 out or 0xE8BE back, and is over when the script ends.

**On the map**, at the tile that it is over:

| Tile | What happens |
|---|---|
| 0x28, mailbox | becomes 0xFF, 10 points, stars |
| 0x0D, target | becomes 0x1D, 10 points, stars |
| below 0x2F | nothing |
| 0xBE, 0xBF, 0xC0 | window: it and the tile below less 0x52, 2 damage, headline 4 |
| 0xC1 | window: it and the tile above less 0x52, 2 damage, headline 4 |
| any other | 5 damage, a splash |

**On an object:** the first of the four papers within 5 units.

| Type | What happens |
|---|---|
| 1 | 50 points, changes its picture to the script 0xE844 |
| 4 | 25 points, stops |
| 5 | 25 points, script 0xE800, stops |
| 6 | 75 points, headline 3, stops |
| 7 | 25 points, script 0xFF2C, stops |
| 8, 13 | 25 points, stops |
| 9 | window: picture 0x2B, 25 damage |

At the end of a leg each mailbox on the list is counted: 0xFF is a delivery, and still 0x28 with a subscriber is a loss.

## Objects

20 places at 0x5D20 of 12 bytes: type, x, y, flags, delay, picture script, movement script, spare, loop count of the pictures, loop count of the movement. The last 4 are for thrown papers. 0 is a free place. The new object takes the first free one.

Flags: bit 0 mirrored, bit 1 upside movement, bit 2 follows the rider, bit 5 position in the window, bit 7 follows only when a random number is below 45.

A delay counts down each pass. When it gets to 0 the object ends. A follower moves on every other pass by 1 towards the rider in x and in y, and turns to him.

**Scripts.** The picture script gives a sprite number below 0x79, one each pass. High byte 0xFF in the address means that the low byte is the sprite. The movement script gives pairs of signed x and y, one each pass. Address 0 stands still.

| Code | Effect |
|---|---|
| `0x7A`, value, address | writes the value |
| `0x7B`, `0x7C` | turns flag bit 1, bit 0 |
| `0x7D` | the object ends |
| `0x7E`, address | go on there |
| `0x7F`, address | go there while the loop count is not 0, and take 1 |
| `0x80`, n | loop count n - 1 |

**Hits the rider:** x from -1 to +1 and y from -2 to +1 of him, for types below 0x18, when he is not blinking. Type 22 is a bundle of papers: 12 papers again, 25 points. Every other type is a crash. A type of 0x18 or more is harmless: 0x18 a paper, 0x19 a thing that is broken or a splash.

## The week

Six days, Monday to Saturday. A day is the way out, the way back, the course, then the bonus and the result. The bonus counts the points and the damage into the score: damage takes points one at a time.

- Nothing delivered: he is fired, and the game ends. This comes first, also when nothing is lost.
- Nothing lost: a clear run. On each side of the street, the non-subscribers get a random number in turn, and the first with less than 200 becomes a subscriber again.
- After Saturday the next street comes, of 4 in turn, with headline 1, and the seed goes up by 1.

The order in the code: delivered is the count at 0x5E83, lost at 0x5E84.

A mailbox that is still 0x28 at the end of its leg is lost, and its house is a non-subscriber from then on.

## Colours that change

On each day the parked car, sprites 0x22 to 0x27, gets one of four colours at random: bright yellow, green, bright cyan or red. The game changes the paper in its attributes.

## Faults of the original

- When all objects of a street have started, the game goes on reading before the start of its list, and starts objects from the sprite table. They are all removed in the next pass, before they show or hit.
- The noise of a broken window and of a splash takes its random numbers from the same series as the game.

## Sound

All sounds are on the beeper, and the game stops while one plays.

| Sound | Where | When |
|---|---|---|
| tune | player 0xF800, data 0xFC02 | at the start, until a key |
| crash of glass | 0x96E8, 200 random pulses | a window, a hit on type 1 |
| splash | 0x970C, 100 random pulses | damage |
| tick | 0x973A | a throw, a key chosen |
| ring | 0x975A, 10 short tones | 25 points, bonus |
| buzz | 0xB948 | a mailbox, papers, type 6 |
| notes | 0xEDA2 with lists of half length and period: 0xEDBF 4 notes, 0xEDCF 4, 0xEDDF 2 | crash, target or mailbox, type 14 starts |

**The tune** starts with 7 bytes at 0xFC02: the tempo, then the addresses of three lists, for two tones and the drums. A list has the addresses of parts, and ends with a 0 and the address where it goes on. A part has these codes:

| Code | Tones | Drums |
|---|---|---|
| below `0x80` | a note: the index of a period in the table at 0xFBD4 | |
| `0x80` | end of the part | the same |
| `0x81` | rest | nothing |
| `0x82` | the next byte is how many ticks the pulse keeps its width | drum |
| `0x83` | the last note goes on | nothing |
| `0x84` | the next byte is added to every note | short noise |
| `0x85` | end of the tune | short noise |
| `0x86`, `0x87` | the note slides down, up, one step every other tick | |
| `0xE0` and up | the length of the notes that follow: (code - 0xDF) times the tempo, in ticks | the same |

A tick is 1/50.9 of a second. A period p is p turns of a loop of 207 T-states. The pulse starts with a width of an eighth of p in the first voice and a quarter in the second, gets thinner by one, and stops at 1.

A note of the other sounds is that of the ROM: a half period of `4 * L + 118` T-states, for DE + 1 periods.

## What is in no item

`tools/map/check.py` lists these ranges of the file:

- `0:5888`: the header of the image, track 0 and the header of track 1. The protected loader.
- The 2304 bytes after the data of each track: the rest of its sector, which repeats the start of the track, and the header of the next track.
- `78336:256965`: filler, and tracks 10 to 39.
- Scratch memory of the original, with what was there when the disk was made: 0xA779-0xB7FF, where the map of a street goes, and single bytes such as 0x97BC, 0xA4D8, 0xC65C and 0xED5F.
- Code that nothing calls: 0x9730, 0xA683, 0xC728, 0xE77B, 0xEC65, 0xF198.
- A script at 0xE9AE that no template uses, the signature at 0xFBBA, and the end of the memory from 0xFFBF.

A second tune, at 0xFC0A, and a text for a high score, at 0xC7ED, are items that the original never uses.
