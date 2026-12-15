#include "nova/rounded_window.hpp"
#include <iostream>
#include <cstdlib>
int main()
{
    for (int w : {1,2,15,320,512})
        for (int h : {1,2,17,420})
            for (int r : {0,1,8,24,512})
            {
                auto spans=Nova::RoundedSpans(w,h,r);
                int end=0;
                for (auto s:spans)
                {
                    if(s.y!=end || s.x<0 || s.width<1 || s.height<1 || s.x*2+s.width!=w) return 1;
                    end+=s.height;
                }
                if(end!=h) return 2;
                if(r==0 && (spans.size()!=1 || spans[0].width!=w)) return 3;
                if(w==320 && h==420 && r==8 && (spans.front().x==0 || spans.back().x!=spans.front().x)) return 4;
            }
    std::cout<<"100 rounded mask geometry checks passed.\n";
}
