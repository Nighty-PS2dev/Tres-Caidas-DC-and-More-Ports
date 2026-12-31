// Native modular store layer. Included by account.cpp after the catalog
// indices and Account methods have been declared.
static int storeN(float css) {
    return int(css * (640.f / 912.f) + .5f);
}
// The modular reference changes layout at 640 x 480.  Keep those native
// measurements separate from the 912 x 684 catalog measurements above.
static int storePx(float css) {
    return int(css + .5f);
}
static void storeTextN(int x,int y,int w,const char *text,unsigned color,
                       art::Face face,float scale,bool center=false) {
    art::labelScaled(x,y,w,text,color,face,center,scale);
}
static void storeText(float x,float y,float w,const char *text,unsigned color,
                      art::Face face,float cssSize,float atlasSize,bool center=false) {
    storeTextN(storeN(x),storeN(y),storeN(w),text,color,face,
               cssSize/(atlasSize*(912.f/640.f)),center);
}
static void storeTextPx(float x,float y,float w,const char *text,unsigned color,
                        art::Face face,float cssSize,float atlasSize,bool center=false) {
    // Native CSS pixels map directly to the atlas's 16/17 px font ems.
    // storeText() retains the extra 912/640 factor for scaled catalog CSS.
    storeTextN(storePx(x),storePx(y),storePx(w),text,color,face,
               cssSize/atlasSize,center);
}
static void storeRound(int x,int y,int w,int h,unsigned color,int radius) {
    if(w<=0 || h<=0)return;
    radius=std::max(0,std::min(radius,std::min(w,h)/2));
    for(int j=0;j<h;j++){
        int dy=std::max(0,radius-1-std::min(j,h-1-j));
        int inset=dy?radius-int(sqrtf(radius*radius-dy*dy)):0;
        ui_quad(x+inset,y+j,x+w-inset,y+j+1,color);
    }
}
static void storeRoundBox(int x,int y,int w,int h,unsigned fill,unsigned border,int radius) {
    storeRound(x,y,w,h,border,radius);
    if(w>4 && h>4)storeRound(x+2,y+2,w-4,h-4,fill,std::max(0,radius-2));
}
static void storeRoundBoxW(int x,int y,int w,int h,unsigned fill,unsigned border,
                           int radius,int borderWidth) {
    storeRound(x,y,w,h,border,radius);
    if(w>2*borderWidth && h>2*borderWidth)
        storeRound(x+borderWidth,y+borderWidth,w-2*borderWidth,h-2*borderWidth,
                   fill,std::max(0,radius-borderWidth));
}
static void storeSkewRound(int x,int y,int w,int h,unsigned color,int radius,float skew) {
    radius=std::max(0,std::min(radius,std::min(w,h)/2));
    for(int j=0;j<h;j++){
        int dy=std::max(0,radius-1-std::min(j,h-1-j));
        int inset=dy?radius-int(sqrtf(radius*radius-dy*dy)):0;
        float shift=(h*.5f-(j+.5f))*skew;
        ui_quad(x+inset+shift,y+j,x+w-inset+shift,y+j+1,color);
    }
}
static void storeSkewRoundBox(int x,int y,int w,int h,unsigned fill,unsigned border,
                              int radius,float skew) {
    storeSkewRound(x,y,w,h,border,radius,skew);
    if(w>4 && h>4)storeSkewRound(x+2,y+2,w-4,h-4,fill,std::max(0,radius-2),skew);
}
static void storeCircle(int cx,int cy,int radius,unsigned color) {
    for(int j=-radius;j<=radius;j++){
        int dx=int(sqrtf(std::max(0,radius*radius-j*j)));
        ui_quad(cx-dx,cy+j,cx+dx+1,cy+j+1,color);
    }
}
// Insets for the three clip paths used by .r1, .r2 and .r3.
static void storeInsets(int rarity,int w,int h,int row,int &left,int &right) {
    left=right=0;
    if(rarity==3){
        int r=std::min(14,std::min(w,h)/2);
        int dy=std::max(0,r-1-std::min(row,h-1-row));
        int inset=dy?r-int(sqrtf(r*r-dy*dy)):0;
        left=right=inset;
        return;
    }
    int d=std::min(11,std::min(w,h)/3);
    if(row<d)right=std::max(right,d-row); // upper-right chamfer
    if(rarity==2 && row>=h-d)left=std::max(left,row-(h-d)); // lower-left chamfer
}
static void storeCardFill(int x,int y,int w,int h,int rarity,unsigned color) {
    for(int j=0;j<h;j++){
        int left,right;storeInsets(rarity,w,h,j,left,right);
        ui_quad(x+left,y+j,x+w-right,y+j+1,color);
    }
}
static void storeCardFrame(int x,int y,int w,int h,int rarity,bool active,
                           unsigned fill) {
    storeCardFill(x,y,w,h,rarity,active?art::yellow:art::white);
    int b=2;
    storeCardFill(x+b,y+b,w-2*b,h-2*b,rarity,fill);
}
static void storeFooterFill(int x,int y,int w,int h,int rarity,int footerY,
                            int footerH,unsigned color) {
    for(int j=0;j<footerH;j++){
        int row=footerY+j;
        int left,right;storeInsets(rarity,w,h,row,left,right);
        ui_quad(x+left,y+footerY+j,x+w-right,y+footerY+j+1,color);
    }
}
static const char *const storeNames[12]={
    "Paquete Feria","Dona","Sarape","Talavera","Medianoche","Flamas",
    "Alebrije","Oro macizo","Forzudo","Trompo","Lagartijas","Maroma"
};
static const char *const storeDisplayNames[6]={
    "Ajolote","Nopalón","Tecolote","Catrina","Jaguar","Tlacuache"
};
static const int storeRarity[12]={2,1,1,1,2,2,2,3,1,1,2,3};
static const int storeBackground[3][7]={
    {shop::SH_DESTACADO_PAQUETE,shop::SH_DESTACADO_ORO,shop::SH_DESTACADO_MAROMA,
     shop::SH_DESTACADO_FLAMAS,shop::SH_DESTACADO_MEDIANOCHE,-1,-1},
    {shop::SH_TRAJES_DONA,shop::SH_TRAJES_SARAPE,shop::SH_TRAJES_TALAVERA,
     shop::SH_TRAJES_MEDIANOCHE,shop::SH_TRAJES_FLAMAS,shop::SH_TRAJES_ALEBRIJE,
     shop::SH_TRAJES_ORO},
    {shop::SH_FESTEJOS_FORZUDO,shop::SH_FESTEJOS_TROMPO,shop::SH_FESTEJOS_LAGARTIJAS,
     shop::SH_FESTEJOS_MAROMA,-1,-1,-1}
};
static const int storeModel[3][7]={
    {shop::SH_MODEL_DESTACADO_0,shop::SH_MODEL_DESTACADO_1,shop::SH_MODEL_DESTACADO_2,
     shop::SH_MODEL_DESTACADO_3,shop::SH_MODEL_DESTACADO_4,-1,-1},
    {shop::SH_MODEL_T_0,shop::SH_MODEL_T_1,shop::SH_MODEL_T_2,shop::SH_MODEL_T_3,
     shop::SH_MODEL_T_4,shop::SH_MODEL_T_5,shop::SH_MODEL_T_6},
    {shop::SH_MODEL_F_0,shop::SH_MODEL_F_1,shop::SH_MODEL_F_2,shop::SH_MODEL_F_3,
     -1,-1,-1}
};
// CSS measurements captured from the modular reference at 912 x 684.
static const float storeX[3][7]={
    {20.0625,312.8125,459.1875,605.5625,751.9375,0,0},
    {20.0625,195.7,371.36,547,722.66,20.0625,195.7},
    {20.0625,195.7,371.36,547,0,0,0}
};
static const float storeY[3][7]={
    {249.25,249.25,249.25,249.25,249.25,0,0},
    {129.21875,129.21875,129.21875,129.21875,129.21875,351.41,351.41},
    {129.21875,129.21875,129.21875,129.21875,0,0,0}
};
static const float storeW[3][7]={
    {286.375,140,140,140,140,0,0},
    {169.27,169.28,169.27,169.28,169.27,169.27,344.92},
    {169.27,169.28,169.27,344.92,0,0,0}
};
static const float storeH[3][7]={
    {230.140625,230.140625,230.140625,230.140625,230.140625,0,0},
    {215.8125,215.8125,215.8125,215.8125,215.8125,215.8,215.8},
    {215.8125,215.8125,215.8125,215.8125,0,0,0}
};
static const char *storeNameItem(int item) {
    for(int row=0;row<12;row++)if(stock[row]==item)return storeNames[row];
    return "";
}
static unsigned storeBase(int rarity) {
    return rarity==0?0xfff6ead0u:rarity==1?0xff0c3f8cu:
           rarity==2?0xff430f80u:0xff8a4300u;
}
static unsigned storeRarityColor(int rarity) {
    static const unsigned colors[4]={0xfff6ead0u,0xff46aefcu,0xffbb58ffu,0xffffd83du};
    return colors[rarity>=0 && rarity<4?rarity:2];
}
static int storeClip(int rarity) {return rarity==1?1:rarity==2?2:3;}
static int storeCatalogPrice(int item) {
    static const int costs[18]={0,0,150,200,250,300,400,500,900,0,0,0,0,120,200,280,400,0};
    return item>=0 && item<18?costs[item]:0;
}
static int storePackageFull(const Profile &p) {
    int total=0;
    for(int i=0;i<3;i++)if(!p.owned(packageParts[i]))total+=storeCatalogPrice(packageParts[i]);
    return total;
}
static void storeEye(int x,int y,int w,int h) {
    int size=storeN(30),margin=storeN(8);
    int cx=x+w-margin-size/2,cy=y+h-margin-size/2;
    storeCircle(cx,cy,size/2,0xb01d0b1fu);
    shop::image(shop::SH_EYE,cx-storeN(11),cy-storeN(11),storeN(22),storeN(22),false,0xffffffffu);
}
static void storeRarityIcon(int x,int y,int rarity) {
    int id=shop::SH_RARITY_COMMON+rarity;
    int size=storeN(rarity==3?22:15),pad=storeN(rarity==3?12:8);
    shop::image(id,x+pad,y+storeN(rarity==3?11:7),size,size,false,
                rarity==3?0xff1d0b1fu:0xffffffffu);
}
static void storeDrawCard(const Account &a,int shelf,int position) {
    int row=shelfRows[shelf][position],item=stock[row],rarity=storeRarity[row];
    int x=storeN(storeX[shelf][position]),y=storeN(storeY[shelf][position]);
    int w=storeN(storeW[shelf][position]),h=storeN(storeH[shelf][position]);
    bool active=a.row==row,owned=a.data.owned(item);
    int pad=storeN(4),ix=x+pad,iy=y+pad,iw=w-2*pad,ih=h-2*pad;
    int artH=storeN(shelf==0?167.53125f:153.203125f);
    int txY=iy+artH,txH=ih-artH;
    storeCardFrame(x,y,w,h,rarity,active,storeBase(rarity));
    int clip=storeClip(rarity),radius=rarity==3?storeN(16):storeN(15.504);
    shop::image(storeBackground[shelf][position],ix,iy,iw,artH,true,0,clip,radius);
    shop::image(storeModel[shelf][position],ix,iy,iw,artH,true,0,clip,radius);
    storeRarityIcon(ix,iy,rarity);
    storeEye(ix,iy,iw,artH);
    if(item==17 && !owned){
        int full=storePackageFull(a.data),price=a.data.price(item),save=full-price;
        if(save>0){
            int tw=storeN(110),th=storeN(27),tx=ix+iw-tw,ty=iy+storeN(12);
            ui_quad(tx,ty,tx+tw,ty+th,art::pink);
            char tag[48];snprintf(tag,sizeof(tag),"Ahorra %d",save);
            storeTextN(tx+storeN(12),ty+storeN(5),tw-storeN(16),tag,art::white,art::Slab,.61f);
        }
    }
    unsigned footer=rarity==3?0xffffd83du:storeBase(rarity);
    storeFooterFill(x,y,w,h,rarity,txY-y,txH,footer);
    unsigned textColor=rarity==3?art::ink:(active?art::yellow:art::white);
    int tx=ix+storeN(8),tw=iw-storeN(16);
    storeTextN(tx,txY+storeN(5),tw,storeNames[row],textColor,art::Slab,.62f);
    int fy=txY+storeN(25);
    if(owned){
        storeTextN(tx,fy,tw,"Es tuyo",textColor,art::Body,.58f);
    }else if(item==17){
        int full=storePackageFull(a.data),price=a.data.price(item);
        char oldText[24],newText[24];
        snprintf(oldText,sizeof(oldText),"%d",full);snprintf(newText,sizeof(newText),"%d",price);
        shop::image(shop::SH_COIN,tx,fy,storeN(18),storeN(18),false);
        storeTextN(tx+storeN(22),fy,storeN(48),oldText,textColor,art::Body,.58f);
        int lineY=fy+storeN(9);ui_quad(tx+storeN(22),lineY,tx+storeN(22)+storeN(38),lineY+1,textColor);
        shop::image(shop::SH_COIN,tx+storeN(82),fy,storeN(18),storeN(18),false);
        storeTextN(tx+storeN(104),fy,storeN(52),newText,textColor,art::Body,.58f);
    }else{
        char price[24];snprintf(price,sizeof(price),"%d",a.data.price(item));
        shop::image(shop::SH_COIN,tx,fy,storeN(18),storeN(18),false);
        storeTextN(tx+storeN(22),fy,tw-storeN(22),price,textColor,art::Body,.58f);
    }
}
static int storeActiveTab(const Account &a) {
    if(a.page==6)return 1;       // Vestidor
    if(a.page==1)return 3;       // Tienda
    if(a.page>=2 && a.page<=5)return 4; // Pase / Misiones / Subir nivel
    return 0;                    // Lobby
}
static void storeTop(const Account &a,bool detail) {
    (void)detail; // #bar h1 is visually hidden by the 640 x 480 reference CSS.
    ui_quad(0,0,640,46,art::ink);
    // Native short-landscape layout: six 52 px layout buttons, skewed by 9°.
    // The pass is gold while inactive and pink while it is the active tab.
    const float skew=0.1583844403f;
    int active=storeActiveTab(a);
    bool vest=a.page==6;
    if(vest)storeTextPx(10,15,124,"VESTIDOR",art::white,art::Slab,17,16,true);
    for(int i=0;i<6;i++){
        bool on=i==active;
        unsigned fill=on?art::pink:i==4?0xfff5a614u:art::sky;
        int x=vest?166+52*i:(on?7+61*i:12+61*i);
        int y=on?9:7,w=vest?44:(on?60:52),h=on?34:32;
        if(on)storeRoundBox(x,y,w,h,fill,art::white,9);
        else storeSkewRoundBox(x,y,w,h,fill,art::white,9,skew);
        int ix=vest?x+14:(on?x+22:x+19),iy=on?18:15,is=on?16:15;
        art::image(art::navBase+i,ix,iy,is,is,true);
    }
    // bpSyncBadges writes the claimable reward + quest count on the pass tab.
    int badge=a.badge();
    if(badge>0){
        int cx=vest?416:(active==4?303:302),cy=active==4?17:15;
        storeCircle(cx+2,cy+2,11,art::ink);
        storeCircle(cx,cy,11,art::ink);
        storeCircle(cx,cy,8,art::yellow);
        char number[24];snprintf(number,sizeof(number),"%d",badge);
        storeTextPx(cx-12,cy-7,24,number,art::ink,art::Body,12,16,true);
    }
    int crowns=0;for(int n:a.data.crowns)crowns+=n;
    const int px[2]={462,544},pw[2]={72,84};
    for(int i=0;i<2;i++){
        int x=vest?484+72*i:px[i],w=vest?(i?76:65):pw[i];
        storeRoundBoxW(x,11,w,24,0xff3a2740u,art::white,9,2);
        art::image(art::navBase+6+i,x+(vest?4:8),11,24,24,true);
        char number[24];snprintf(number,sizeof(number),"%d",i?a.data.coins:crowns);
        storeTextPx(x+(vest?29:39),15,w-(vest?33:48),number,art::white,art::Slab,18,16,false);
    }
}
static void storeShelves(const Account &a) {
    const float xs[3]={279.5,415.5,520.5},ws[3]={127,96,112};
    const char *names[3]={"Destacado","Trajes","Festejos"};
    for(int i=0;i<3;i++){
        int x=storeN(xs[i]),y=storeN(75.21875),w=storeN(ws[i]),h=storeN(40);
        storeRoundBox(x,y,w,h,i==a.shelf?art::pink:art::ink,art::white,storeN(10));
        storeTextN(x+storeN(8),y+storeN(10),w-storeN(16),names[i],art::white,art::Slab,.66f,true);
    }
}
static void storeFooter(const Account &a) {
    (void)a;
    ui_quad(0,storeN(625.40625),640,480,art::ink);
    storeText(20.0625,643.90625,300,"Cada lucha da de 40 a 160 fichas.",art::white,
              art::Body,16,17,false);
    int x=storeN(815.9375),y=storeN(631.40625),w=storeN(76),h=storeN(46.59375);
    storeRoundBox(x,y,w,h,0xff4a3a4du,0xff4a3a4du,storeN(12));
    storeTextN(x+storeN(8),y+storeN(10),w-storeN(16),"Volver",art::white,art::Body,.66f,true);
}
static void storePanel(int x,int y,int w,int h,unsigned color) {
    int inset=storePx(28.16);
    for(int j=0;j<h;j++){
        int left=inset*(h-j)/h;
        ui_quad(x+left,y+j,x+w,y+j+1,color);
    }
}
static void storeCast(const Account &a,int selected,int x,int y) {
    (void)selected;
    // geometry._t order used by the reference cast grid, not numeric id order.
    static const int order[6]={0,3,1,4,5,2};
    const float cell=(330.f-5.f*5.f)/6.f;
    int previewItem=a.preview(),selectedItem=a.selectedItem();
    for(int i=0;i<6;i++){
        int ch=order[i];
        int skinCh=selectedItem>=0 && selectedItem<11?selectedItem:a.data.skin[ch];
        // y3() uses the first package component for every portrait.
        if(previewItem==17)skinCh=packageParts[0];
        int cx=storePx(x+i*(cell+5.f)),cy=storePx(y),size=storePx(cell);
        if(ch==a.detailChar)storeRound(cx-4,cy-4,size+8,size+8,art::white,12);
        storeRound(cx,cy,size,size,0xff000000u|FIGHTER_MAIN[ch],10);
        art::image(art::portrait(ch,skinCh),cx,cy,size,size,true);
    }
}
static void storePlate(int x,int y,int w,int h,unsigned color) {
    for(int j=0;j<h;j++){
        float t=(j+.5f)/h;
        int left=storePx(12.f*(1.f-t)),right=storePx(12.f*t);
        ui_quad(x+left,y+j,x+w-right,y+j+1,color);
    }
}
static void storeDetail(const Account &a) {
    storeTop(a,true);
    int item=a.preview(),row=a.row,rarity=storeRarity[row];
    bool package=item==17,owned=a.data.owned(item);
    // Native #vbox geometry measured at 640 x 480 in the reference.
    storePanel(storePx(262.390625f),storePx(46),storePx(377.609375f),storePx(434),storeBase(rarity));
    const float cx=276.390625f,cw=349.609375f;
    const char *kind=package?"Paquete":item<11?"Traje":"Festejo";
    const char *rarityName=rarity==0?"común":rarity==1?"raro":rarity==2?"épico":"de leyenda";
    char rarityText[64];snprintf(rarityText,sizeof(rarityText),"%s %s",kind,rarityName);
    // align-content:center; the package has five grid rows, other items four.
    float headerY=package?143.46875f:164.46875f;
    unsigned rarityColor=storeRarityColor(rarity);
    shop::image(shop::SH_RARITY_COMMON+rarity,storePx(cx),storePx(headerY),
                storePx(19.5f),storePx(19.5f),false,rarityColor);
    storeTextPx(cx+29,headerY,cw-29,rarityText,rarityColor,art::Slab,15,16,false);
    storeTextPx(cx,headerY+25.25f,cw,storeNames[row],art::white,art::Slab,30,16,false);
    float partsY=headerY+61.25f;
    if(package){
        const float widths[3]={94,87,92};
        float px=cx;
        for(int i=0;i<3;i++){
            int x=storePx(px),y=storePx(partsY),w=storePx(widths[i]);
            storeRoundBoxW(x,y,w,36,i==a.detailPart?art::pink:art::ink,art::white,10,3);
            storeTextPx(px+3,partsY+10,widths[i]-6,storeNameItem(packageParts[i]),
                        art::white,art::Slab,15,16,true);
            px+=widths[i]+9;
        }
    }
    float castY=package?headerY+103.25f:headerY+61.25f;
    storeCast(a,a.detailChar,storePx(cx),storePx(castY));
    int price=owned?0:a.data.price(item),missing=price>a.data.coins?price-a.data.coins:0;
    char status[160];
    if(owned)snprintf(status,sizeof(status),"Ya es suyo. ¿Quién se lo pone?");
    else if(missing)snprintf(status,sizeof(status),"Te faltan %d fichas. Cada lucha da hasta 160.",missing);
    else snprintf(status,sizeof(status),"Tienes %d fichas y te quedarían %d.",a.data.coins,a.data.coins-price);
    float textY=castY+56.84375f;
    storeTextPx(cx,textY,cw,status,art::white,art::Body,16,17,false);
    float rowY=textY+27.59375f;
    bool enough=!owned && a.data.coins>=price;
    unsigned actionFill=owned||enough?art::pink:0x33ffffffu;
    storeRound(storePx(cx),storePx(rowY),storePx(207.78125f),storePx(51.375f),actionFill,14);
    storeTextPx(cx+20,rowY+16,167.78125f,owned?"Equipar":"Comprar",art::white,art::Slab,19,16,false);
    if(!owned){
        shop::image(shop::SH_COIN,storePx(cx+121.640625f),storePx(rowY+13.5f),24,24,false);
        char priceText[24];snprintf(priceText,sizeof(priceText),"%d",price);
        storeTextPx(cx+151.640625f,rowY+16.46875f,60,priceText,art::white,art::Slab,18,16,false);
    }
    float backX=490.171875f,backY=rowY+7.234375f;
    storeRound(storePx(backX),storePx(backY),57,37,0x6b000000u,12);
    storeTextPx(backX+11,backY+9,35,"Volver",art::white,art::Body,14,17,true);
    // Name plate over the native 3D preview, including its diagonal clip path.
    int shown=a.detailChar>=0 && a.detailChar<6?a.detailChar:0;
    storePlate(storePx(50.890625f),storePx(421.53125f),storePx(167),storePx(50.796875f),art::ink);
    storeTextPx(70.890625f,426.53125f,127,storeDisplayNames[shown],art::white,art::Slab,20,16,true);
    storeTextPx(70.890625f,449.53125f,127,"Arrástralo para girarlo",art::white,art::Body,14,17,true);
}
void Account::drawStore(int) const {
    if(detail)storeDetail(*this);
    else{
        storeTop(*this,false);
        storeShelves(*this);
        for(int p=0;p<shelfCount();p++)storeDrawCard(*this,shelf,p);
        storeFooter(*this);
    }
}

static const char *vestName(int cat,int row) {
    return cat==0?FIGHTER_NAMES[row]:cat==1?SKIN_NAMES[row]:FEST_NAMES[row];
}
static bool vestOwned(const Profile &p,int cat,int row) {
    return cat==0 || p.owned(cat==1?row:11+row);
}
static int vestOwnedCount(const Profile &p,int cat) {
    if(cat==0)return 6;
    int count=0,n=cat==1?11:6;
    for(int i=0;i<n;i++)count+=p.owned(cat==1?i:11+i);
    return count;
}
static int vestArt(const Account &a,int cat,int row) {
    if(cat==0)return art::portrait(row,a.data.skin[row]);
    int item=cat==2?11+row:row;
    int id=art::thumb[item];
    // Original, Rayo, Brazos and Cumbia have no dedicated thumbnail in the
    // current atlas. A portrait with the corresponding suit is a real fallback.
    if(id<0)id=art::portrait(a.dressChar,item<11?item:a.data.skin[a.dressChar]);
    return id;
}
static const char *const storeDisplayNicks[6]={
    "El remolino de Xochimilco","La espina que no se dobla",
    "El ojo de la medianoche","La elegancia eterna",
    "La garra de la selva","El muertito mentiroso"
};
void Account::drawVestidor(int) const {
    using namespace art;
    storeTop(*this,false);
    ui_quad(0,46,640,480,0xff221032);
    const int ch=dressChar;
    // Character preview and the six-character selector remain visible in
    // both the category view and the item grids.
    storeRound(14,58,320,374,ink,14);
    storeRound(20,64,308,362,0xff3a2740u,12);
    storeRound(42,80,264,232,0xff512b6a,18);
    image(portrait(ch,data.skin[ch]),60,84,228,224,true);
    storePlate(40,316,270,70,ink);
    storeTextPx(56,325,238,FIGHTER_NAMES[ch],white,Slab,24,16,true);
    storeTextPx(56,354,238,storeDisplayNicks[ch],yellow,Body,14,17,true);
    for(int i=0;i<6;i++){
        int x=28+i*49,y=394;
        if(i==ch)storeRound(x-3,y-3,42,42,white,9);
        storeRound(x,y,36,36,0xff000000u|FIGHTER_MAIN[i],8);
        image(portrait(i,data.skin[i]),x,y,36,36,true);
    }
    const char *titles[3]={"Luchador","Trajes","Festejos"};
    if(dressCat<0){
        // The three explicit Vestidor categories, matching the reference's
        // category-first entry rather than silently opening the shop.
        for(int cat=0;cat<3;cat++){
            int x=358,y=64+cat*120,w=282,h=108;
            bool on=row==cat;
            storeRoundBox(x,y,w,h,on?pink:ink,white,12);
            storeTextPx(x+14,y+11,164,titles[cat],white,Slab,22,16,false);
            const char *current=cat==0?FIGHTER_NAMES[ch]:
                cat==1?SKIN_NAMES[data.skin[ch]]:FEST_NAMES[data.fest[ch]];
            storeTextPx(x+14,y+42,174,current,yellow,Body,15,17,false);
            char count[48];
            int total=cat==0?6:cat==1?11:6;
            snprintf(count,sizeof(count),"%d / %d",vestOwnedCount(data,cat),total);
            storeTextPx(x+14,y+70,174,count,white,Body,14,17,false);
            int itemRow=cat==0?ch:cat==1?data.skin[ch]:data.fest[ch];
            int id=vestArt(*this,cat,itemRow);
            image(id,x+194,y+10,76,88,true);
        }
    }else{
        storeRound(350,58,290,374,ink,14);
        storeTextPx(364,69,262,titles[dressCat],yellow,Slab,22,16,false);
        int count=dressCat==0?6:dressCat==1?11:6;
        int cols=dressCat==0?2:3,cw=dressCat==0?126:82,chh=dressCat==0?78:65;
        int gap=dressCat==0?8:7;
        for(int i=0;i<count;i++){
            int x=362+(i%cols)*(cw+gap),y=104+(i/cols)*(chh+gap);
            bool selected=i==row;
            bool equipped=dressCat==0?i==ch:dressCat==1?data.skin[ch]==i:data.fest[ch]==i-11;
            bool owned=vestOwned(data,dressCat,i);
            storeRoundBox(x,y,cw,chh,selected?pink:owned?UI_RO:0xff512b6a,
                          selected?yellow:white,8);
            if(equipped)ui_quad(x+5,y+4,x+cw-5,y+6,yellow);
            int id=vestArt(*this,dressCat,i);
            image(id,x+5,y+5,cw-10,chh-25,true);
            storeTextPx(x+4,y+chh-18,cw-8,vestName(dressCat,i),
                        owned?white:0xffb9a8bdu,Body,11,17,true);
        }
    }
    const char *help=dressCat<0?
        "CRUCETA CATEGORÍA   X ABRIR   O VOLVER":
        dressCat==0?"CRUCETA ELEGIR   TRIÁNGULO LUCHADOR   O VOLVER":
        "CRUCETA ARTÍCULO   TRIÁNGULO LUCHADOR   X EQUIPAR   O VOLVER";
    storeTextPx(20,443,600,help,white,Body,14,17,false);
}
