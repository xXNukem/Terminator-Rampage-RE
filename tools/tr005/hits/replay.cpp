// Build only the diagnostic driver. Use exactly the control sequence,
// optional pose replay and candidate projection in the regression suite.
#include "../../../src/simulation/target.cpp"
#include "../../../tests/fidelity.cpp"
#include <fstream>
#include <iomanip>

using namespace tr;
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const Data data(argv[1]);
    const auto levels = loadLevels(data);
    Art images(data);
    std::string label, frames;
    unsigned seed;
    Sweep t{};
    std::cout << "label,seed,j,angle,px,py,eyeX,eyeY,weapon,cooldown,shots,hits,rng,hp,mark,"
                 "owner,aligned,alignedOwner,id,item,x,y,depth,side,pose,direction,age,frame,burst,wait,"
                 "file,cfa,flip,left,top,width,height,texX,indices\n";
    while (std::cin >> label >> seed >> t.floor >> t.x >> t.y >> t.targetX >> t.targetY >> t.bearing >> frames) {
        Game game(levels,t.floor);
        if (seed) game.state.startRandom(seed);
        const auto& player = game.state.player;
        const auto& actors = game.floor().actors;
        const auto pointer = [&](const Actor* a) {
            if (!a || !a->item) return 0;
            return 0x101e + 28 * int(std::count_if(actors.data(),a,[](const auto& x) {
                return x.item >= 12 && x.item <= 18;
            }));
        };
        const auto target = std::find_if(actors.begin(),actors.end(),[&](const auto& a){return t.matches(&a);});
        require(target!=actors.end(), "missing original placement");
        const int first = t.floor==13 ? 3 : 2;
        for (int j=first;j<94;j+=2) {
            sweepTick(game,t,j);
            const auto eye=dosPivot(player.pose);
            const auto angle=dosDirection(player.pose.angle);
            const auto owner=game.identify();
            const auto alignedOwner=replayFrame(game,t,frames.at((j-first)/2));
            const auto aligned=t.matches(alignedOwner);
            for (const auto& a:actors) {
                if (!a.targetable()) continue;
                const auto o=offset(a.pos,eye,angle);
                if (o.depth<=0 || std::abs(o.side)>384) continue;
                const auto pose=monster(a,eye,game.state.ticks);
                const auto& image=images.get(pose.file,pose.frame);
                const int scale=a.item==18 ? 384:256;
                const int wide=image.width*scale/256;
                int high=image.height*scale/256;
                if(a.item==14 || a.item==15) high=high*192/256;
                const auto& map=game.level();
                const int base=(a.item<=13 ? flightHeight(a):map.supportZ(map.at(int(a.pos.x),int(a.pos.y))))-
                                spriteBaseOffset(pose);
                const int w=wide*160/o.depth,h=high*160/o.depth;
                const int x=159+o.side*160/o.depth-w/2;
                const int y=99+(60-base-high)*160/o.depth;
                if(&a!=&*target && &a!=owner && (x>=170 || x+w<=150 || o.depth>1600)) continue;
                std::cout<<label<<','<<seed<<','<<j<<','<<angle<<','<<t.x<<','<<t.y<<','<<128*eye.x<<','<<128*eye.y
                         <<','<<player.weapon<<','<<player.cooldown<<','<<player.shots<<','<<player.hits
                         <<','<<game.state.randomDraws<<','<<a.hp<<','<<pointer(&*target)<<','<<pointer(owner)
                         <<','<<aligned<<','<<pointer(alignedOwner)<<','<<pointer(&a)<<','<<a.item<<','<<a.pos.x*128<<','<<a.pos.y*128
                         <<','<<o.depth<<','<<o.side<<','<<a.pose<<','<<dosDirection(a.angle)<<','<<a.age
                         <<','<<a.attackFrame<<','<<a.burst<<','<<a.cooldown<<','<<pose.file<<','<<pose.frame
                         <<','<<pose.mirror<<','<<x<<','<<y<<','<<w<<','<<h;
                if (x<=160 && x+w>160) {
                    int tx=(160-x)*((image.width<<8)/w)>>8;
                    if (pose.mirror) tx=image.width-1-tx;
                    const auto mask=sample(map,a,std::size_t(&a-actors.data()),{eye,player.pose.angle},
                                           Level::eyeUnits,game.state.ticks,o);
                    std::cout<<','<<tx<<','<<std::hex<<std::setfill('0');
                    for(int i=std::max(0,y);i<std::min(200,y+h);++i){
                        const int ty=(i-y)*((image.height<<8)/h)>>8;
                        const auto pixel=image.pixels.at(ty*image.width+tx);
                        if(x<160 && y<199)
                            require(mask.pixels[i]==bool(pixel), "CFA coverage differs from target mask");
                        std::cout<<std::setw(2)<<int(pixel);
                    }
                    std::cout<<std::dec;
                } else std::cout<<",-1,";
                std::cout<<'\n';
            }
        }
    }
}
