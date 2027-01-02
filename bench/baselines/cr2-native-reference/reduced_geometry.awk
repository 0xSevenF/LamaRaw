# Parse selected raw IFD from the independent container inspector. Geometry
# is derived from measured SOF and C640 groups, not a coverage claim.
function val(s){sub(/^[^=]*=/,"",s);return s}
function fail(s){print "native geometry unresolved: " s > "/dev/stderr";bad=1;exit 2}
$1=="CR2" {raw=val($4)+0;size=val($5)+0}
$1=="IFD" {inside=(val($2)+0==raw);if(inside)seen++}
inside&&$1=="tag=0100" {rw=$5+0}
inside&&$1=="tag=0101" {rh=$5+0}
inside&&$1=="tag=0103" {compression=$5+0}
inside&&$1=="tag=0111" {off=$5+0;offs=val($3)+0}
inside&&$1=="tag=0117" {len=$5+0;lens=val($3)+0}
inside&&$1=="tag=c640" {slice_count=$5+0;first=$6+0;last=$7+0;tag_count=val($3)+0}
inside&&$1=="SOF3" {
  split($2,d,"x");sw=d[1]+0;sh=d[2]+0;bits=val($3)+0;comps=val($4)+0;
  split(val($6),sampling,":");hs=sampling[1]+0;vs=sampling[2]+0;
  c2=val($8);c3=val($10)
}
inside&&$1=="SOS" {sc=val($2)+0;pred=val($3)+0;pt=val($4)+0}
END{
  if(bad)exit 2
  if(seen!=1||!raw||!size||compression!=6||offs!=1||lens!=1||len<=0||off<=0||off+len>size)fail("raw IFD strip bounds")
  if(bits!=15||comps!=3||hs!=2||(vs!=1&&vs!=2)||c2!="1:1"||c3!="1:1"||sc!=3||pred!=1||pt!=0)fail("not established native scan")
  if(!sw||!sh||sw%2||sh%vs)fail("scan shape")
  words=2*vs+2
  if(tag_count!=3||slice_count<0||slice_count>64||!last||last%words||(slice_count&&(!first||first%words)))fail("slice shape")
  cols=slice_count*first/words+last/words
  groups=(sw/2)*(sh/vs)
  if(!cols||groups%cols)fail("slice group count")
  rows=groups/cols;w=cols*2;h=rows*vs
  if((rw==0)!=(rh==0)||(rw&&rw!=w)||(rh&&rh!=h))fail("recorded raster and slices conflict")
  printf "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d",raw,off,len,sw,sh,vs,w,h,rw,rh,groups*words,slice_count,first,last,size
  for(i=0;i<slice_count;i++)printf " %d",first*2/words
  printf " %d\n",last*2/words
}
