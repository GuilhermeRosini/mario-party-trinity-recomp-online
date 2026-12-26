// Daisy's and Waluigi's icons for the blocks of MP2's and MP1's Chance Time, drawn for Trinity in each game's own way
// (#479): MP2's a thin navy line round a coloured hat or hair, the face the block's yellow; MP1's a thick dark line
// round a head of one colour. Neither game has one of theirs, and MP3's blocks show round faces, nothing of this kind.
// src/combined.cpp's chance_icons puts them in the games' own pictures.

#pragma once

#include <cstdint>
#include <string_view>

namespace chance_art {

constexpr int SIZE = 32, COLOURS = 16;
// The characters a pixel is written as, each its place in the icon's colours: the block's, the line's, then the rest.
constexpr std::string_view INKS = ".#abcdefghijklmn";

struct Icon {
    uint16_t colours[COLOURS]; // RGBA5551, 0 none
    const char* rows[SIZE];
};

constexpr Icon MP2[2] = {
    // Waluigi
    { { 0xEF47, 0x201F, 0x8975, 0x8393, 0xBD8D, 0x5A19, 0x50A9, 0xD649,
          0x415B, 0xA491, 0x692F, 0x309D, 0x72D5, 0x3863, 0x7931, 0x6297 },
        {
            "..............fhc...............",
            "............fd###gh.............",
            "...........hjliame#gc...........",
            "..........k#eaaaaaml#nc.........",
            "........fd#iaaaaaaaail#nf.......",
            ".......fglmaaaaaaaaaaailjh......",
            ".......h#maaaaaaaaaaaaaae#f.....",
            ".......nlaaaaaaaaaaaaaaaa#h.....",
            ".......jeaaaaaaaaaaaaaaaa#h.....",
            "......c#maaaaaaaaaaaaaaam#c.....",
            "......blaaaaaaaaaaaaaaaam#c.....",
            "......jeaaaaaaaaaaaaaaaaalgf....",
            ".....n#aaaaaaaaaaaaaaaaaaaljf...",
            "....n#iaaaaaaaaaaaaaaaaaaaald...",
            "..fg#maaaaaaaamiimaaaaaaaaaej...",
            ".cjlaaaaaaame######eimaaaaaed...",
            ".glaaaaaame#j#jdg#jnj#lemaa#h...",
            ".jeaaaaie#jhc#c..h#f.cbj#le#f...",
            ".b#lel##dh.fbj....jbf...cd#d....",
            "..hdnbc..hg##d....d##jnf..ff.f..",
            "...kf...c#bcdn....ndfhjk....bc..",
            "...bgf..hj..dn....kd..nn...kj...",
            "...c#jbcb#nj#d....d#jnjkchg#k...",
            "....g########j...f##########f...",
            "....c#########c..b#########b....",
            ".....cg####gfdn.fjbcg####gh.....",
            ".......chhkj.c#kgg..jkhhc.......",
            "..........f#h.hgnf.h#f..........",
            "...........bjf.....gn...........",
            "............ggf...k#f...........",
            "............fg#gdj#h............",
            "..............hbkbf.............",
        } },
    // Daisy
    { { 0xEF47, 0x201F, 0xEB45, 0xF849, 0xFFFF, 0x6A57, 0xAD0F, 0xAA4D,
          0x8815, 0xC5B5, 0xCE0B, 0x5119, 0x51E5, 0x9411, 0xCAC9, 0x83AD },
        {
            "...............ll...............",
            ".............i####i.............",
            "..........ldldjbbjdldl..........",
            ".........d#j##gbbg##j#d.........",
            ".........#gbg#gbbg#gbg#.........",
            "........i#bbbgbbbbgbbb#i........",
            "........i#bbbbbbbbbbbb#i........",
            ".........#gj########jg#.........",
            ".......id##jffffffffj##di.......",
            "......e#jfaaaaaaaaaaaafj#e......",
            ".....i#jaaaaaaaaaaaaaaaaj#i.....",
            ".....jjaaaaaaaajmaaaaaaaajj.....",
            "....d#aaaaaaaaaddaaaaaaaaa#d....",
            "....#faaaaaaaaamjaaaaaaaaaf#....",
            "...e#aaaaaaaaaam#aaaaaaaaaa#e...",
            "...l#aaaaaaafmamjamfaaaaaaa#l...",
            "...e#aaaaaf###jfjj###faaaaa#e...",
            "...e#aaaam#diej##jeid#maaaa#e...",
            "...e#aaaajj....ll....jjaaaa#e...",
            "...e#aaam#l..........l#maaa#e...",
            "...djamkk#e..........e#kkmajd...",
            "..i#fmjhckl..........lkchjmf#i..",
            "..jjadhccc#..........#ccchdajj..",
            ".l#mafkccnd..........dncckfam#l.",
            "i#faaamkn#j..........j#nkmaaaf#i",
            "e#jaaaamfm#e........e#mfmaaaaj#e",
            ".e#jmaaamd#j........j#dmaaamj#e.",
            "..ij#jjj#jli........ilj#jjj#ji..",
            "....eddli..............ildde....",
            "................................",
            "................................",
            "................................",
        } },
};

constexpr Icon MP1[2] = {
    // Waluigi
    { { 0xFD01, 0x2011, 0x91B5, 0x58E3, 0x71CB, 0xC3C5, 0x3057, 0x712B, 0x40CF, 0xE483, 0x489D, 0x8171, 0x8A89 },
        {
            "................................",
            "...............hdkcckd..........",
            ".............dg########ch.......",
            "...........hc#####ee#####k......",
            "...........c##ebjaaaafi###c.....",
            "..........d##iaaaaaaaaaje##k....",
            "..........c##aaaaaaaaaaaae##d...",
            ".........h##iaaaaaaaaaaaaj##g...",
            ".......hk###jaaaaaaaaaaaaab##d..",
            ".....hc####baaaaaaaaaaaaaaa##k..",
            ".....c#####eeibjaaaaaaaaaaae#c..",
            ".....dg####ee###ifaaaaaaaaae#c..",
            "......hc###iajfi##ebjaaaaaae#c..",
            "........dg##faaaji####eee####c..",
            ".........k##jaaaaajbieeeee###d..",
            ".......hk##iaaaaaaaaaaaaaf##c...",
            "....dkg####jaaaaaaaaaaaaai##h...",
            "..hc#####ijaaaaaaaaffaaaab##....",
            ".hg###ibjaaaaaaaaaaf#faaaf##h...",
            ".c##baaaaaaaaaaaaaaf#eaaaf##d...",
            "h##baaaaaaaaaaaaaaai##aaaf##h...",
            "d##faaaaajffaaaaaab##iaaje#g....",
            ".g##bfbie###ijaafi###faf###d....",
            ".d##################baj###d.....",
            "..dc###gkg####i###efaai##d......",
            "........d##ebjaajjaaaj##k.......",
            "........c##aaaaaaaaaab##h.......",
            "........c##faaaaaaaaai#g........",
            "........d###eibbbbbbb##k........",
            ".........dg############d........",
            "...........dcgg###ggggc.........",
            "................................",
        } },
    // Daisy
    { { 0xFD01, 0x2011, 0xCA83, 0x694B, 0x99C7, 0x408F, 0xBB85, 0xB245, 0xDC43, 0x9AC9, 0x7A0B, 0x304F, 0x510D },
        {
            "..............eiie..............",
            ".............i####i.............",
            "........gi##b##jj##b##ig........",
            "........k######aa######k........",
            ".......g##kk##jaaj##kk##g.......",
            ".......e##fad#daad#daf##e.......",
            ".......e##fafbcaacbfaf##e.......",
            ".......g##kbkddddddkbk##g.......",
            ".......gj##############jg.......",
            "......e####jdkbbbbkdj####e......",
            ".....e###bfaaaaaaaaaafb###e.....",
            "....gj##faaaaaaaaaaaaaaf##jg....",
            "....i##caaaaaaaaaaaaaaaac##i....",
            "...g##baaaaaaaaaaaaaaaaaab##g...",
            "...h##faaaaaaaaaaaaaaaaaaf##h...",
            "...h##aaaaaaaaaaaaaaaaaaaa##h...",
            "...h##aaaaaaaaaaaaaaaaaaaa##h...",
            "...h##aaaaaaaaaaaaaaaaaaaa##h...",
            "...h##aaaaaabdbffbdbaaaaaa##h...",
            "...i##aaaaad###jj###daaaaa##i...",
            "...d#kaaaai##k####k##iaaaak#d...",
            "..h##cf##ck#k.e##e.k#kf##cc##h..",
            ".gj#dab##bd#i..gg..i#db##bad#jg.",
            ".k##fafddfd#k......k#dfddfaf##k.",
            "h##baaaaaab##......##baaaaaab##h",
            "i##dfaaaaac##e....e##caaaaafd##i",
            ".b##jcaacbj##i....i##jbcaacj##b.",
            "..h##########e....e##########h..",
            "...ed#####be........eb#####de...",
            ".....ehhg..............ghhe.....",
            "................................",
            "................................",
        } },
};

} // namespace chance_art
