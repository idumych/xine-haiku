// skin_test.cpp: host check of the skinconfig reader against the xinetic skin.
//   test/skin_test SKINDIR
#include <cassert>
#include <cstdio>

#include "../src/skin.h"

int main(int argc, char** argv)
{
	Skin s;
	assert(argc > 1 && s.Load(argv[1]));
	assert(s.Global("skin.name") == "Xinetic");

	const SkinElement* play = s.Find("Play");
	assert(play && play->GetInt("coords.x") == 430 && play->GetInt("coords.y") == 8);
	PixRef p = play->Pix("pixmap");
	assert(p.file == "MainBits2.png" && p.x == 0 && p.y == 0 && p.w == 72 && p.h == 21);

	const SkinElement* vol = s.Find("SliderVol");
	assert(vol->Get("slider.type") == "vertical" && vol->Pix("slider.pixmap").w == 126);

	// colour values contain '#': not a comment
	assert(s.Find("AutoPlayGUI")->Get("label.color") == "#9fa4ad");

	// pixmap_format given once applies to every label on that image
	PixFormat f = s.FormatFor("LettersA.png");
	assert(f.charsPerRow == 32 && f.Count() == 192 && f.Index('0') == 16 && f.Index(160) == 96);
	assert(Skin::ParseFormat("(32!32-127)").Count() == 96);
	assert(Skin::ParseFormat("(0!32-127)").charsPerRow == 32);  // garbled: no division by zero
	assert(Skin::ParseFormat("(x!32-127)").charsPerRow == 32);

	assert(s.Find("BackGround")->Pix("pixmap").w == -1);  // whole image
	printf("skin_test: ok (%zu elements)\n", s.Elements().size());
	return 0;
}
