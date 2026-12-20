// The extension is independent of the 48 stable destinations. Motion and
// struck modes are mutually exclusive. rise doubles as tension on struck modes.
static const Seed drift_bank[]={
 /* Glass Wake: a hard FM tine settles into two opening, slightly detuned waves. */
 {{.05f,.22f,.17f,.79f,.99f,.56f,.045f,.68f,
   .405f,.09f,.29f,.89f,.12f,.03f,.10f,.012f,
   .48f,.55f,.76f,.012f,.39f,.095f,.46f,.40f,
   .04f,.33f,.09f,.18f,.58f,.38f,.47f,.32f,
   .52f,.52f,.54f,.31f,.50f,.56f,.75f,.80f,
   .43f,.26f,.65f,.67f,.80f,.50f,.47f,.69f},
   831915u,0,23,6,0,38,1,1,24,0x334f4e47u,{0},3,0,
   1,14,93,92,39,241,18,209,239,43,151,0,0,0,0,0},
 /* Vesper Reed: an uneven slow orbit through a resonant midrange. */
 {{.58f,.89f,.38f,.205f,.50f,.47f,.047f,.39f,
   .29f,.45f,.69f,.45f,.16f,.08f,.195f,.28f,
   .56f,.72f,.58f,.24f,.46f,.42f,.57f,.79f,
   .035f,.31f,.165f,.33f,.32f,.47f,.22f,.56f,
   .36f,.55f,.53f,.22f,.50f,.45f,.62f,.78f,
   .45f,.68f,.83f,.68f,.68f,.50f,.52f,.64f},
   836597u,0,32,6,0,27,5,1,26,0x334f4e47u,{0},3,0,
   2,5,41,65,97,202,179,244,39,21,102,0,0,0,0,0},
 /* Arc Molt: velocity opens a short, sharply focused spray of sidebands. */
 {{.16f,.51f,.215f,.27f,.82f,.49f,.07f,.72f,
   .48f,.145f,.39f,.46f,.36f,.34f,.085f,.07f,
   .48f,.64f,.42f,.07f,.31f,.40f,.30f,.74f,
   .035f,.185f,.105f,.11f,.27f,.24f,.21f,.22f,
   .36f,.41f,.61f,.16f,.5f,.60f,.41f,.86f,
   .60f,.28f,.52f,.71f,.63f,.50f,.42f,.69f},
   856395u,0,24,6,0,22,10,1,33,0x334f4e47u,{0},3,0,
   3,6,16,66,30,71,244,197,211,38,62,0,0,0,0,0},
 /* The struck bank is a separate voice. Tune the exciter and four modes,
    then use the same downstream envelope, SVF, transfer and stereo returns. */
#define BODY(CUT,MOD,RES,DRIVE,REL,CHOR,AIR) {0,0,0,0,.5f,.5f,0,.5f, \
   CUT,MOD,RES,.33f,DRIVE,.01f,.07f,.003f, \
   .52f,.855f,REL,.02f,.41f,.42f,.36f,.42f, \
   0,.12f,0,.03f,.41f,.27f,CHOR,.34f, \
   .46f,.48f,.62f,.19f,.50f,.50f,.50f,.50f, \
   .50f,.50f,.72f,.68f,.69f,.50f,.5f,AIR}
 {BODY(.635f,.035f,.22f,.13f,.74f,.19f,.69f),
   873517u,0,24,6,0,36,3,1,31,0x334f4e47u,{0},3,0,
   0,0,88,0,0,0,0,0,0,0,0,0,1,221,29,156},
 {BODY(.517f,.06f,.23f,.28f,.54f,.27f,.58f),
   879814u,0,25,6,0,17,9,1,35,0x334f4e47u,{0},3,0,
   0,0,54,0,0,0,0,0,0,0,0,0,2,145,117,39},
 {BODY(.68f,.20f,.26f,.21f,.685f,.34f,.56f),
   881279u,0,28,6,0,27,6,1,38,0x334f4e47u,{0},3,0,
   0,0,175,0,0,0,0,0,0,0,0,0,3,227,46,209}
#undef BODY
};
