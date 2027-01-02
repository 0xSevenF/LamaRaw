#!/usr/bin/env perl
# Independent bounded classic BE native direct Nikon metadata cross-check.
# No arbitrary TIFF tag payload export, no image decode.
use strict;use warnings;
@ARGV==8 or die "input note_offset note_size raw_offset raw_size curve_offset width height\n";
my($f,$no,$nl,$off,$len,$want,$w,$h)=@ARGV;open my $s,"<:raw",$f or die;my $size=-s $s;
sub bytes{my($a,$n,$lo,$hi)=@_;die "bounds" if $a<$lo||$a>$hi||$n>$hi-$a;seek($s,$a,0)or die;my $b;read($s,$b,$n)==$n or die;return $b}
sub u16{unpack("n",$_[0])}sub u32{unpack("N",$_[0])}
sub table{my($a,$lo,$hi)=@_;my $n=u16(bytes($a,2,$lo,$hi));die "ifd count" if !$n||$n>4096;my $b=bytes($a+2,12*$n+4,$lo,$hi);my %tags;for my $j(0..$n-1){my $e=substr($b,12*$j,12);my $tag=u16(substr($e,0,2));push @{$tags{$tag}},[u16(substr($e,2,2)),u32(substr($e,4,4)),substr($e,8,4),$a+2+12*$j+8]};return(\%tags,2+12*$n+4)}
sub one{my($d,$t)=@_;die "selected tag ambiguity" unless exists $d->{$t}&&@{$d->{$t}}==1;return $d->{$t}->[0]}
sub value{my($d,$t)=@_;my $e=one($d,$t);die "scalar" unless $e->[1]==1&&($e->[0]==3||$e->[0]==4);return $e->[0]==3?u16(substr($e->[2],0,2)):u32($e->[2])}
die "raw/note overlap" unless $no+$nl<=$off&&$off+$len<=$size;
my $header=bytes(0,8,0,$size);die "classic BE TIFF" unless substr($header,0,4) eq "MM\x00\x2a";my($root)=table(u32(substr($header,4,4)),0,$size);my $sub=one($root,330);die "subifd range" unless $sub->[0]==4&&$sub->[1]>=1&&$sub->[1]<=32;my $subdata=$sub->[1]==1?$sub->[2]:bytes(u32($sub->[2]),$sub->[1]*4,0,$size);my $matched=0;for my $a(unpack("N*",$subdata)){my($d)=table($a,0,$size);next unless exists $d->{262}&&value($d,262)==32803;die "wrong raw shape" unless value($d,256)==$w&&value($d,257)==$h&&value($d,258)==12&&value($d,259)==34713&&value($d,273)==$off&&value($d,279)==$len&&value($d,277)==1&&value($d,278)==$h;$matched++}die "raw count" unless $matched==1;
my($ex)=table(value($root,34665),0,$size);my $ne=one($ex,37500);die "note bounds" unless $ne->[0]==7&&$ne->[1]==$nl&&u32($ne->[2])==$no;
my $nh=bytes($no,18,$no,$no+$nl);die "note2/16 BE" unless substr($nh,0,14) eq "Nikon\0\x02\x10\0\0MM\x00\x2a";my $base=$no+10;my $a=$base+u32(substr($nh,14,4));my($d,$span)=table($a,$base,$no+$nl);my $ce=one($d,0x96);my $co=$base+u32($ce->[2]);die "curve bounded" unless $ce->[0]==7&&$ce->[1]==1412&&$co==$want&&$co>=$a+$span;my $flag=one($d,0x93);die "flag" unless $flag->[0]==3&&$flag->[1]==1&&u16(substr($flag->[2],0,2))==1;my $curve=bytes($co,$ce->[1],$base,$no+$nl);die "curve version/count" unless substr($curve,0,2) eq "\x44\x10"&&u16(substr($curve,10,2))==683;print "bounded classic BE raw+note2/16; raw=$off/$len shape=$w x $h; note=$no/$nl table=$a/$span curve=$co/1412 flag1 unique; version4410 count683 preds=",join(",",map{u16(substr($curve,2+2*$_,2))}0..3),"\n";
